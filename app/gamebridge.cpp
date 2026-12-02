#include "gamebridge.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <QtCore/QVariantMap>

#include "core/candidates.hpp"
#include "core/hint.hpp"
#include "core/secret.hpp"

namespace {
// Пауза между тиками автоцикла Solving; Fast/Turbo — без паузы.
constexpr int kThinkNormalMs = 450;
constexpr int kThinkFastMs = 0;
// Иерархия силы уровней — бюджетами оценки (см. bc::AiBudget) и вероятностью
// промаха: промах — ход вслепую из live (bc::pickRandomConsistent), «потратил
// ход впустую», но остаётся согласованным (ИИ тупит, не говорит невозможное).
// «Новичок» — anti-greedy: ВСЕГДА maximize-выбор (худший вопрос пула, бюджет
// {50, 1M, 1}) плюс иногда слепой тычок — «логика начинающего»: угадывает
// направление, мажет в деталях. Кап пар ограничивает время хода (по замерам: «Мастер»
// 26M пар ≈ 250 мс ≤ 500 мс на core 0); «Средний» дополнительно берёт ход
// из двух лучших, а не строго лучший, и на огромных live получает меньший
// пул (5M пар). p — стартовые значения, калибровка под окно 10/50/90 при
// лимите 5 (±5 п.п.) — за ревьюером.
constexpr double kBlunderNovice = 0.5;
constexpr double kBlunderMiddle = 0.25;
constexpr double kBlunderMaster = 0.10;
constexpr bc::AiBudget kBudgetNovice{50, 1'000'000, 1};
constexpr bc::AiBudget kBudgetMiddle{300, 5'000'000, 2};
constexpr bc::AiBudget kBudgetMaster{1500, 26'000'000, 1};

// Пулы ленты «Ход мыслей» (Solving): вкусовые фразы и шаблоны вывода;
// перевод — tr с контекстом GameBridge, выбор — rng_ моста. НИКАКИХ фраз
// о секрете или промахах ИИ (лента не должна выдавать бланчеры).
QStringList flavorThoughts() {
  static const QStringList pool = {
      GameBridge::tr("Хм, что же ты загадал…"),
      GameBridge::tr("Так, от этого можно оттолкнуться"),
      GameBridge::tr("Интересный поворот…"),
      GameBridge::tr("Кажется, я близок"),
      GameBridge::tr("Немного логики — и ты раскрыт"),
      GameBridge::tr("Проверю одну гипотезу"),
  };
  return pool;
}

// Шаблоны вывода (%1 — число следующего хода ИИ, не секрет).
QStringList conclusionThoughts() {
  static const QStringList pool = {
      GameBridge::tr("Значит, пробую: %1"),
      GameBridge::tr("Мой вывод — это %1"),
      GameBridge::tr("Похоже, ты загадал %1"),
  };
  return pool;
}
}  // namespace

GameBridge::GameBridge(QObject* parent)
    : QObject(parent), rng_(std::random_device{}()) {
  thinkTimer_.setSingleShot(true);
  connect(&thinkTimer_, &QTimer::timeout, this, &GameBridge::onThinkTimeout);
}

int GameBridge::attemptsUsed() const noexcept {
  // int: значение потребляется QML (значения ≤ десятков), std::size_t здесь только внутри ядра.
  return static_cast<int>(game_.history.size());
}

int GameBridge::aiAttemptsUsed() const noexcept {
  return mode_ == Solving ? attemptsUsed() : 0;
}

QVariantList GameBridge::history() const {
  QVariantList out;
  out.reserve(static_cast<qsizetype>(game_.history.size()));
  int num = 0;
  for (const bc::Feedback& f : game_.history) {
    QVariantMap row;
    row[QStringLiteral("num")] = ++num;
    row[QStringLiteral("attempt")] = QString::fromStdString(f.guess);
    row[QStringLiteral("bulls")] = f.score.bulls;
    row[QStringLiteral("cows")] = f.score.cows;
    out.append(std::move(row));
  }
  return out;
}

QString GameBridge::secret() const {
  // Раскрытие по концу партии: инвариант ядра — UI не видит секрет до финиша.
  return (phase_ == Won || phase_ == Lost)
             ? QString::fromStdString(game_.secret)
             : QString();
}

void GameBridge::startGame(int len, bool repeat, int limit) {
  const bc::GameConfig cfg{len, repeat};
  if (!bc::isValidGameConfig(cfg)) {
    emit errorOccurred(tr("Длина числа — от 2 до 10"));
    return;
  }
  if (limit < 0) {
    emit errorOccurred(tr("Лимит попыток не может быть отрицательным"));
    return;
  }

  const bc::GameConfig old = game_.config;
  const bool hadHistory = !game_.history.empty();
  game_ = bc::createGame(cfg, rng_);
  if (mode_ != Guessing) {
    mode_ = Guessing;
    emit modeChanged();
  }
  if (hintUsed_) {
    hintUsed_ = false;
    emit hintUsedChanged();
  }
  if (cfg.length != old.length) {
    emit lengthChanged();
  }
  if (cfg.allowRepeat != old.allowRepeat) {
    emit allowRepeatChanged();
  }
  if (attemptLimit_ != limit) {
    attemptLimit_ = limit;
    emit attemptLimitChanged();
  }
  if (hadHistory) {
    emit historyChanged();
  }
  if (phase_ != Playing) {
    phase_ = Playing;
    emit phaseChanged();
  }
}

void GameBridge::applyPreset(int idx) {
  if (!bc::isValidPresetIdx(idx)) {
    emit errorOccurred(tr("Неизвестный пресет"));
    return;
  }
  const bc::Preset& p = bc::presetByIdx(idx);
  // game_.config до старта партии — текущие настройки Setup'а: их читает
  // length()/allowRepeat(), startGame перезапишет состояние целиком.
  const bc::GameConfig old = game_.config;
  game_.config = p.config;
  if (game_.config.length != old.length) {
    emit lengthChanged();
  }
  if (game_.config.allowRepeat != old.allowRepeat) {
    emit allowRepeatChanged();
  }
  if (attemptLimit_ != p.attemptLimit) {
    attemptLimit_ = p.attemptLimit;
    emit attemptLimitChanged();
  }
}

int GameBridge::presetForSettings(int len, bool repeat, int limit) const {
  return bc::presetForSettings(bc::GameConfig{len, repeat}, limit);
}

void GameBridge::submitGuess(const QString& guess) {
  if (phase_ != Playing) {
    emit errorOccurred(tr("Партия не идёт"));
    return;
  }
  if (mode_ != Guessing) {
    emit errorOccurred(tr("Сейчас ход компьютера"));
    return;
  }

  const int len = game_.config.length;
  if (guess.size() != len) {
    emit errorOccurred(tr("Введите %1 цифр").arg(len));
    return;
  }
  if (!std::all_of(guess.cbegin(), guess.cend(),
                   [](QChar c) { return c >= u'0' && c <= u'9'; })) {
    emit errorOccurred(tr("Используйте только цифры"));
    return;
  }
  if (!game_.config.allowRepeat) {
    for (int i = 0; i < len; ++i) {
      if (guess.indexOf(guess.at(i), i + 1) != -1) {
        emit errorOccurred(tr("Цифры не должны повторяться"));
        return;
      }
    }
  }

  try {
    bc::attempt(game_, guess.toStdString());
  } catch (const std::invalid_argument& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }
  emit historyChanged();

  if (bc::isFinished(game_)) {
    phase_ = Won;
  } else if (attemptLimit_ > 0 &&
             game_.history.size() >=
                 static_cast<std::size_t>(attemptLimit_)) {
    phase_ = Lost;
  }
  if (phase_ != Playing) {
    emit phaseChanged();
  }
}

void GameBridge::startSolving(int len, bool repeat, int level,
                              const QString& secret, int aiLimit) {
  const bc::GameConfig cfg{len, repeat};
  if (!bc::isValidGameConfig(cfg)) {
    emit errorOccurred(tr("Длина числа — от 2 до 10"));
    return;
  }
  if (level < static_cast<int>(AiLevel::Novice) ||
      level > static_cast<int>(AiLevel::Master)) {
    emit errorOccurred(tr("Неизвестный уровень ИИ"));
    return;
  }
  if (aiLimit != 0 && aiLimit < 5) {
    emit errorOccurred(tr("Лимит ходов ИИ не меньше 5"));
    return;
  }

  const std::string sec = secret.toStdString();
  if (!sec.empty() && !bc::isValidSecret(cfg, sec)) {
    emit errorOccurred(repeat ? tr("Введите число из %1 цифр").arg(len)
                              : tr("Введите %1 цифр без повторов").arg(len));
    return;
  }

  std::vector<std::string> space;
  try {
    if (bc::countSecrets(cfg) > bc::kMaxSecrets) {
      emit errorOccurred(
          tr("Слишком большой набор чисел: максимум %1").arg(bc::kMaxSecrets));
      return;
    }
    space = bc::allSecrets(cfg);
  } catch (const std::length_error& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }

  const bc::GameConfig old = game_.config;
  const bool hadHistory = !game_.history.empty();
  // Секрет (введённый или сгенерированный) нужен приложению для авто-вердиктов;
  // ИИ его не знает: live_ — полный набор, согласуется по вердиктам.
  try {
    game_ = bc::createGame(cfg, rng_, sec);
  } catch (const std::invalid_argument& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }
  candidates_ = std::move(space);
  live_.resize(candidates_.size());
  for (std::size_t i = 0; i < live_.size(); ++i) {
    live_[i] = static_cast<std::uint32_t>(i);
  }
  if (aiAttemptLimit_ != aiLimit) {
    aiAttemptLimit_ = aiLimit;
    emit aiAttemptLimitChanged();
  }
  aiLostByLimit_ = false;
  thinkStage_ = 0;
  pendingPick_.clear();
  liveBeforeLast_ = 0;
  lastThought_.clear();

  if (mode_ != Solving) {
    mode_ = Solving;
    emit modeChanged();
  }
  if (cfg.length != old.length) {
    emit lengthChanged();
  }
  if (cfg.allowRepeat != old.allowRepeat) {
    emit allowRepeatChanged();
  }
  const auto lvl = static_cast<AiLevel>(level);
  if (aiLevel_ != lvl) {
    aiLevel_ = lvl;
    emit aiLevelChanged();
  }
  if (hadHistory) {
    emit historyChanged();
  }
  if (!currentAiGuess_.isEmpty()) {
    currentAiGuess_.clear();
    emit currentAiGuessChanged();
  }
  if (paused_) {
    paused_ = false;
    emit pausedChanged();
  }
  if (!aiThinking_) {
    aiThinking_ = true;
    emit aiThinkingChanged();
  }
  if (phase_ != Playing) {
    phase_ = Playing;
    emit phaseChanged();
  }
  startThinking();
}

void GameBridge::aiMove() {
  if (phase_ != Playing || mode_ != Solving || paused_) {
    return;
  }
  // Один ход вне таймера (API автотестов): та же цепочка «Хода мыслей»,
  // но все фразы идут сразу перед показом хода.
  thinkTimer_.stop();
  thinkStage_ = 0;
  emitFlavorThought();
  emitFactualThought();
  std::string pick;
  try {
    pick = chooseMove();
  } catch (const std::invalid_argument& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }
  const QString conclusion =
      pickThought(conclusionThoughts()).arg(QString::fromStdString(pick));
  if (!conclusion.isEmpty()) {
    emit thoughtReady(conclusion);
  }
  playMove(pick);
}

void GameBridge::submitVerdict(int bulls, int cows) {
  if (phase_ != Playing || mode_ != Solving) {
    emit errorOccurred(tr("Партия не идёт"));
    return;
  }
  if (aiThinking_ || currentAiGuess_.isEmpty()) {
    emit errorOccurred(tr("Дождитесь хода компьютера"));
    return;
  }
  const int len = game_.config.length;
  if (bulls < 0 || cows < 0) {
    emit errorOccurred(tr("Ответ не может быть отрицательным"));
    return;
  }
  if (bulls + cows > len) {
    emit errorOccurred(tr("Быков и коров вместе не больше %1").arg(len));
    return;
  }
  if (bulls == len && cows != 0) {
    emit errorOccurred(tr("Все %1 быков — коров нет").arg(len));
    return;
  }

  const bc::Feedback fb{currentAiGuess_.toStdString(), bc::Score{bulls, cows}};
  try {
    liveBeforeLast_ = live_.size();
    bc::filterConsistent(candidates_, live_, fb);
  } catch (const std::invalid_argument& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }
  game_.history.push_back(fb);
  emit historyChanged();

  if (bulls == len) {
    thinkTimer_.stop();
    phase_ = Won;  // победил ИИ
    emit phaseChanged();
    return;
  }
  if (live_.empty()) {
    // Противоречие игрока: ни один секрет не согласуется с ответами.
    // Решение: фиксируем поражение партии (Lost) + текст ошибки в UI.
    thinkTimer_.stop();
    emit errorOccurred(
        tr("Противоречие: нет числа, согласованного с вашими ответами"));
    phase_ = Lost;
    emit phaseChanged();
    return;
  }
  if (!aiThinking_) {
    aiThinking_ = true;
    emit aiThinkingChanged();
  }
  startThinking();
}

void GameBridge::setPaused(bool on) {
  if (paused_ == on || phase_ != Playing || mode_ != Solving) {
    return;
  }
  paused_ = on;
  emit pausedChanged();
  if (on) {
    thinkTimer_.stop();
  } else if (aiThinking_) {
    startThinking();
  }
}

void GameBridge::setSpeed(enum Speed s) {
  if (speed_ == s) {
    return;
  }
  speed_ = s;
  emit speedChanged();
  if (aiThinking_ && !paused_ && phase_ == Playing && mode_ == Solving) {
    startThinking();
  }
}

int GameBridge::thinkDelayMs() const noexcept {
  switch (speed_) {
    case Fast:
      return kThinkFastMs;
    case Turbo:
      return 0;
    case Normal:
      break;
  }
  return kThinkNormalMs;
}

void GameBridge::startThinking() {
  if (!paused_) {
    thinkTimer_.start(thinkDelayMs());
  }
}

QString GameBridge::pickThought(const QStringList& pool) {
  if (pool.isEmpty()) {
    return {};
  }
  std::uniform_int_distribution<int> dist(0, pool.size() - 1);
  QString text = pool[dist(rng_)];
  // одна и та же фраза дважды подряд — брак ленты: перерисовываем.
  while (pool.size() > 1 && text == lastThought_) {
    text = pool[dist(rng_)];
  }
  lastThought_ = text;
  return text;
}

void GameBridge::emitFlavorThought() {
  const QString text = pickThought(flavorThoughts());
  if (!text.isEmpty()) {
    emit thoughtReady(text);
  }
}

void GameBridge::emitFactualThought() {
  // Честная статистика live_ до/после последнего фильтра; секрета нет.
  QStringList pool;
  pool << tr("Отсекаю: осталось %1 вариантов").arg(live_.size());
  if (!game_.history.empty()) {
    pool << tr("Этот ход убирает до %1 кандидатов")
                .arg(liveBeforeLast_ - live_.size());
    const bc::Feedback& last = game_.history.back();
    pool << tr("Последняя подсказка: %1 быков, %2 коров")
                .arg(last.score.bulls)
                .arg(last.score.cows);
  }
  const QString text = pickThought(pool);
  if (!text.isEmpty()) {
    emit thoughtReady(text);
  }
}

std::string GameBridge::chooseMove() {
  // Промах — бросок до выбора хода; вслепую — но из live: согласованный
  // ход, ИИ тратит ход, не говоря невозможного.
  std::uniform_real_distribution<double> dice(0.0, 1.0);
  const double blunder =
      aiLevel_ == AiLevel::Novice
          ? kBlunderNovice
          : aiLevel_ == AiLevel::Middle ? kBlunderMiddle : kBlunderMaster;
  if (dice(rng_) < blunder) {
    return bc::pickRandomConsistent(candidates_, live_, rng_);
  }
  if (aiLevel_ == AiLevel::Novice) {
    // «Новичок» — anti-greedy: системно бестолковые вопросы (логика есть
    // и та же, выводы кривые), бюджет ниже — тот же пул оценки.
    return bc::pickExpectedSplit(candidates_, live_, kBudgetNovice, rng_,
                                 /*maximize=*/true);
  }
  const bc::AiBudget& budget =
      aiLevel_ == AiLevel::Middle ? kBudgetMiddle : kBudgetMaster;
  return bc::pickExpectedSplit(candidates_, live_, budget, rng_);
}

void GameBridge::playMove(const std::string& pick) {
  if (pick.empty()) {
    return;
  }
  const QString guess = QString::fromStdString(pick);
  if (guess != currentAiGuess_) {
    currentAiGuess_ = guess;
    emit currentAiGuessChanged();
  }
  emit newAiGuess(guess);

  try {
    const bc::Score score = bc::attempt(game_, pick);
    liveBeforeLast_ = live_.size();
    bc::filterConsistent(candidates_, live_, bc::Feedback{pick, score});
  } catch (const std::invalid_argument& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }
  emit historyChanged();

  if (bc::isFinished(game_)) {
    thinkTimer_.stop();
    if (aiThinking_) {
      aiThinking_ = false;
      emit aiThinkingChanged();
    }
    phase_ = Won;  // победил ИИ
    emit phaseChanged();
    return;
  }
  if (aiAttemptLimit_ > 0 && game_.history.size() >=
                                 static_cast<std::size_t>(aiAttemptLimit_)) {
    // ИИ не уложился в лимит — проиграл, победил игрок (Lost раскрывает
    // секрет); автоцикл гасим.
    thinkTimer_.stop();
    if (aiThinking_) {
      aiThinking_ = false;
      emit aiThinkingChanged();
    }
    aiLostByLimit_ = true;
    phase_ = Lost;
    emit phaseChanged();
    return;
  }
  if (!aiThinking_) {
    aiThinking_ = true;
    emit aiThinkingChanged();
  }
  startThinking();
}

void GameBridge::onThinkTimeout() {
  // Тики одного хода: вкусовая фраза → фактическая → вывод (в нём ЧИСЛО
  // хода, который покажем тиком позже) → сам ход с авто-вердиктом.
  if (phase_ != Playing || mode_ != Solving || paused_) {
    return;
  }
  switch (thinkStage_) {
    case 0:
      emitFlavorThought();
      ++thinkStage_;
      startThinking();
      return;
    case 1:
      emitFactualThought();
      ++thinkStage_;
      startThinking();
      return;
    case 2: {
      std::string pick;
      try {
        pick = chooseMove();
      } catch (const std::invalid_argument& e) {
        emit errorOccurred(QString::fromUtf8(e.what()));
        return;
      }
      if (pick.empty()) {
        return;
      }
      pendingPick_ = std::move(pick);
      const QString conclusion =
          pickThought(conclusionThoughts()).arg(QString::fromStdString(
              pendingPick_));
      if (!conclusion.isEmpty()) {
        emit thoughtReady(conclusion);
      }
      ++thinkStage_;
      startThinking();
      return;
    }
    default:
      playMove(pendingPick_);
      thinkStage_ = 0;
      return;
  }
}

void GameBridge::requestHint() {
  if (hintUsed_) {
    emit errorOccurred(tr("Подсказка уже использована"));
    return;
  }
  if (phase_ != Playing || mode_ != Guessing) {
    emit errorOccurred(tr("Сейчас не время"));
    return;
  }
  hintUsed_ = true;
  emit hintUsedChanged();
  const bc::Hint hint = bc::makeHint(game_, rng_);
  emit hintReady(hint.index + 1, hint.digit);
}

void GameBridge::reset() {
  thinkTimer_.stop();
  std::vector<std::string>().swap(candidates_);
  std::vector<std::uint32_t>().swap(live_);
  thinkStage_ = 0;
  pendingPick_.clear();
  liveBeforeLast_ = 0;
  lastThought_.clear();
  aiLostByLimit_ = false;
  if (hintUsed_) {
    hintUsed_ = false;
    emit hintUsedChanged();
  }
  if (!game_.history.empty()) {
    game_.history.clear();
    emit historyChanged();
  }
  if (attemptLimit_ != 0) {
    attemptLimit_ = 0;
    emit attemptLimitChanged();
  }
  if (aiAttemptLimit_ != 0) {
    aiAttemptLimit_ = 0;
    emit aiAttemptLimitChanged();
  }
  if (mode_ != Guessing) {
    mode_ = Guessing;
    emit modeChanged();
  }
  if (!currentAiGuess_.isEmpty()) {
    currentAiGuess_.clear();
    emit currentAiGuessChanged();
  }
  if (aiThinking_) {
    aiThinking_ = false;
    emit aiThinkingChanged();
  }
  if (paused_) {
    paused_ = false;
    emit pausedChanged();
  }
  if (phase_ != Setup) {
    phase_ = Setup;
    emit phaseChanged();
  }
}
