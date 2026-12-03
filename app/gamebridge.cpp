#include "gamebridge.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include <QtCore/QDateTime>
#include <QtCore/QVariantMap>

#include "core/hint.hpp"
#include "core/pastuh.hpp"
#include "sounds.hpp"
#include "statsstore.hpp"

namespace {
/// «2026-12-02T14:33» — единый формат дат сохранения (records и achievements).
std::string nowIso() {
  return QDateTime::currentDateTime()
      .toString(QStringLiteral("yyyy-MM-ddTHH:mm"))
      .toStdString();
}

QString achievementTitle(bc::AchievementId id) {
  for (std::size_t i = 0; i < bc::achievementCount(); ++i) {
    const bc::AchievementDef& d = bc::achievements()[i];
    if (id == d.id)
      return QString::fromUtf8(d.title);
  }
  return QString();
}

bool hasCows(const std::vector<bc::Feedback>& history) {
  for (const bc::Feedback& f : history)
    if (f.score.cows > 0)
      return true;
  return false;
}

/// Стандартные разрешения экрана (реш. заказчика 2026-12-03, PR #23); порядок и
/// строки совпадают с моделью SettingsPage.qml, вне списка — молча дефолт.
constexpr const char* const kResolutionPresets[] = {"1024x768", "1280x720",
                                                    "1366x768", "1600x900",
                                                    "1920x1080"};

bool isPresetResolution(const std::string& wh) {
  for (const char* p : kResolutionPresets)
    if (wh == p)
      return true;
  return false;
}

/// Русская согласующая форма «попытка» для оборота «за N …»:
/// 1 — попытку, 2–4 — попытки, 11–14 и 5–9/0 — попыток.
QString attemptsWord(int n) {
  const int a = n % 100, b = n % 10;
  if (a >= 11 && a <= 14) {
    return QStringLiteral("попыток");
  }
  if (b == 1) {
    return QStringLiteral("попытку");
  }
  if (b >= 2 && b <= 4) {
    return QStringLiteral("попытки");
  }
  return QStringLiteral("попыток");
}
}  // namespace

GameBridge::GameBridge(QObject* parent)
    : QObject(parent), rng_(std::random_device{}()) {
  // Чтение хранилища — ровно один раз на запуск (дальше только запись на финал);
  // вместе со статистикой сеются и счётчики ачивок (stats_.counters).
  const store::LoadResult saved = store::loadStats();
  stats_ = std::move(saved.stats);
  settings_ = saved.settings;
  tampered_ = saved.tampered;
  if (tampered_) {
    settings_ = store::Settings{};  // из подделанного сейва настройки не применяем
    // №6 «Куда я попал»: выдача сразу при детекте подделки. До clearStats файл
    // не лечится, так что факт живёт в кэше и на диск попадёт только после
    // сброса (сброс чистит и её — следующая подделка выдаст заново, по ТЗ 08).
    grantAchievements(bc::onEvent(stats_.counters, bc::SaveTampered{}));
  } else if (!isPresetResolution(settings_.resolution)) {
    // значение вне нового списка (например записанный раньше "860x572") — молча
    // дефолт 1280x720 (ТЗ: сейф-значение вне списка пресетов маппится на дефолт)
    settings_.resolution = "1280x720";
  }
}

int GameBridge::attemptsUsed() const noexcept {
  // int: значение потребляется QML (значения ≤ десятков), std::size_t здесь только внутри ядра.
  return static_cast<int>(game_.history.size());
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
  // Раскрытие по концу партии/раунда: инвариант ядра — UI не видит секрет до финиша.
  return (phase_ == Won || phase_ == Lost)
             ? QString::fromStdString(game_.secret)
             : QString();
}

QVariantList GameBridge::hotseatScore() const {
  QVariantList out;
  out << match_.wins[0] << match_.wins[1];
  return out;
}

QString GameBridge::sequenceError(const QString& seq) const {
  const int len = game_.config.length;
  if (seq.size() != len) {
    return tr("Введите %1 цифр").arg(len);
  }
  if (!std::all_of(seq.cbegin(), seq.cend(),
                   [](QChar c) { return c >= u'0' && c <= u'9'; })) {
    return tr("Используйте только цифры");
  }
  if (!game_.config.allowRepeat) {
    for (int i = 0; i < len; ++i) {
      if (seq.indexOf(seq.at(i), i + 1) != -1) {
        return tr("Цифры не должны повторяться");
      }
    }
  }
  return QString();
}

void GameBridge::startMatch(int len, bool repeat, int limit) {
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
  match_ = bc::startMatch(bc::RoundConfig{len, repeat, limit});
  roundText_.clear();
  game_ = bc::GameState{};
  game_.config = cfg;
  if (hintUsed_) {
    hintUsed_ = false;
    emit hintUsedChanged();
  }
  if (mode_ != Hotseat) {
    mode_ = Hotseat;
    emit modeChanged();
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
  emit hotseatChanged();
  phase_ = MakerSecret;
  emit phaseChanged();
}

void GameBridge::submitSecret(const QString& secret) {
  if (mode_ != Hotseat || phase_ != MakerSecret) {
    emit errorOccurred(tr("Секрет сейчас не вводят"));
    return;
  }
  const QString error = sequenceError(secret);
  if (!error.isEmpty()) {
    emit errorOccurred(error);
    return;
  }
  try {
    game_ = bc::createGame(game_.config, rng_, secret.toStdString());
  } catch (const std::invalid_argument& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }
  emit historyChanged();  // раунд начинается с пустой истории
  phase_ = Veil;
  emit phaseChanged();
}

void GameBridge::beginGuessing() {
  if (phase_ != Veil) {
    emit errorOccurred(tr("Передача устройства не идёт"));
    return;
  }
  phase_ = Playing;
  emit phaseChanged();
}

void GameBridge::submitVerdict(const QString& guess, int bulls, int cows) {
  if (mode_ != Hotseat || phase_ != Playing) {
    emit errorOccurred(tr("Раунд двух игроков не идёт"));
    return;
  }
  const QString error = sequenceError(guess);
  if (!error.isEmpty()) {
    emit errorOccurred(error);
    return;
  }
  // Вердикт судьи-человека: за рамками игры — за пределами длины.
  const int len = game_.config.length;
  if (bulls < 0 || cows < 0 || bulls > len || bulls + cows > len) {
    emit errorOccurred(tr("Вердикт не может быть больше %1 цифр").arg(len));
    return;
  }
  // Единственное место, где вердикт НЕ считает приложение (решение заказчика):
  // судит второй игрок, секрет для пересчёка не раскрываем и не трогаем.
  game_.history.push_back(bc::Feedback{guess.toStdString(), bc::Score{bulls, cows}});
  emit historyChanged();
  reportAttempt(bc::EventMode::Hotseat);

  const bool solved = bulls == len;
  if (solved || (attemptLimit_ > 0 &&
                 game_.history.size() >= static_cast<std::size_t>(attemptLimit_))) {
    finishHotseatRound(solved);
  }
}

void GameBridge::finishHotseatRound(bool solved) {
  const int guesser = bc::turnIndex(bc::otherTurn(match_.maker));
  const int attempts = attemptsUsed();
  const bc::RoundOutcome out = bc::finishRound(match_, solved, attempts);
  if (solved)
    reportGameWon();
  if (bc::matchFinished(match_) && out.winner >= 0) {
    // Счёт по раундам: раунд берёт отгадывающий, угадав свой секрет; чужой
    // раунд достаётся, если соперник не угадал. 2:0 — соперник не угадал ничего.
    const int loser = out.winner == 0 ? 1 : 0;
    const bc::MatchWon ev{match_.guessed[out.winner] + (match_.guessed[loser] ? 0 : 1)};
    grantAchievements(bc::onEvent(stats_.counters, ev));
  }

  const QString p1 = tr("Игрок 1");
  const QString p2 = tr("Игрок 2");
  // «Матч за …» требует винительного («за Игрока 1»), словарь — именительный.
  const QString p1gen = tr("Игрока 1");
  const QString p2gen = tr("Игрока 2");
  QString text;
  if (out.result == bc::RoundResult::OpponentPending) {
    const QString what = solved
                             ? tr("%1 угадал за %2 %3")
                                   .arg(guesser == 0 ? p1 : p2, QString::number(attempts),
                                        attemptsWord(attempts))
                             : tr("%1 не угадал за %2 %3")
                                   .arg(guesser == 0 ? p1 : p2, QString::number(attempts),
                                        attemptsWord(attempts));
    text = tr("%1. Теперь %2 загадывает, а %3 отгадывает.")
               .arg(what, bc::turnIndex(match_.maker) == 0 ? p1 : p2,
                    bc::turnIndex(match_.maker) == 0 ? p2 : p1);
  } else if (out.result == bc::RoundResult::FewerAttempts) {
    text = tr("%1 угадал за %2 %3, %4 — за %5 %6. Матч за %7: меньше попыток.")
               .arg(out.winner == 0 ? p1 : p2)
               .arg(match_.attempts[out.winner])
               .arg(attemptsWord(match_.attempts[out.winner]))
               .arg(out.winner == 0 ? p2 : p1)
               .arg(match_.attempts[1 - out.winner])
               .arg(attemptsWord(match_.attempts[1 - out.winner]))
               .arg(out.winner == 0 ? p1gen : p2gen);
  } else if (out.result == bc::RoundResult::OpponentMissed) {
    text = tr("%1 угадал, %2 не успел. Матч за %3.")
               .arg(out.winner == 0 ? p1 : p2, out.winner == 0 ? p2 : p1,
                    out.winner == 0 ? p1gen : p2gen);
  } else if (match_.guessed[0]) {  // оба угадали одинаково
    text = tr("Оба угадали за %1 %2 — ничья.")
               .arg(match_.attempts[0])
               .arg(attemptsWord(match_.attempts[0]));
  } else {
    text = tr("Никто не угадал — ничья.");
  }
  roundText_ = text;

  phase_ = solved ? Won : Lost;  // конец раунда: оверлей счёта поверх GamePage
  emit hotseatChanged();
  emit phaseChanged();
  emit roundEnded(out.winner, text);
}

void GameBridge::nextRound() {
  if (mode_ != Hotseat || bc::matchFinished(match_)) {
    emit errorOccurred(tr("Следующего раунда нет"));
    return;
  }
  if (phase_ != Won && phase_ != Lost) {
    emit errorOccurred(tr("Раунд ещё не завершён"));
    return;
  }
  game_.history.clear();
  game_.secret.clear();  // секрет прошлого раунда не переживает смену ролей
  phase_ = MakerSecret;
  emit historyChanged();
  emit hotseatChanged();
  emit phaseChanged();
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
  if (mode_ != Guessing) {  // выход из хот-сита без reset: матч снимается
    match_ = bc::MatchState{};
    roundText_.clear();
    mode_ = Guessing;
    emit modeChanged();
    emit hotseatChanged();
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
  if (mode_ == Hotseat) {  // в хот-сите вердит судья — submitVerdict
    emit errorOccurred(tr("В режиме двух игроков вердикт вводит второй игрок"));
    return;
  }
  const QString error = sequenceError(guess);
  if (!error.isEmpty()) {
    emit errorOccurred(error);
    return;
  }

  try {
    bc::attempt(game_, guess.toStdString());
  } catch (const std::invalid_argument& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }
  emit historyChanged();
  reportAttempt(bc::EventMode::Single);
  // Морда пастуха на вердикт: вердикт уже в game_.history, не дублируем.
  const bc::Score& s = game_.history.back().score;
  emit pastuhEmotion(static_cast<int>(bc::reactTo(s.bulls, s.cows)));

  if (bc::isFinished(game_)) {
    phase_ = Won;
  } else if (attemptLimit_ > 0 &&
             game_.history.size() >=
                 static_cast<std::size_t>(attemptLimit_)) {
    phase_ = Lost;
  }
  if (phase_ != Playing) {
    emit pastuhEmotion(static_cast<int>(bc::reactTo(phase_ == Won)));
    if (phase_ == Won)
      reportGameWon();
    recordFinishedGame(phase_ == Won);
    emit phaseChanged();
  }
}

void GameBridge::requestHint() {
  if (mode_ == Hotseat) {
    emit errorOccurred(tr("Подсказки доступны только в одиночной игре"));
    return;
  }
  if (hintUsed_) {
    emit errorOccurred(tr("Подсказка уже использована"));
    return;
  }
  if (phase_ != Playing) {
    emit errorOccurred(tr("Сейчас не время"));
    return;
  }
  hintUsed_ = true;
  emit hintUsedChanged();
  const bc::Hint hint = bc::makeHint(game_, rng_);
  emit hintReady(hint.index + 1, hint.digit);
}

void GameBridge::reset() {
  if (hintUsed_) {
    hintUsed_ = false;
    emit hintUsedChanged();
  }
  if (mode_ != Guessing) {  // выход из хот-сита: матч и его секрет снимаются
    match_ = bc::MatchState{};
    roundText_.clear();
    game_.secret.clear();  // и из Veil (история пуста) — оборонительно
    mode_ = Guessing;
    emit modeChanged();
    emit hotseatChanged();
  }
  if (!game_.history.empty()) {
    game_.history.clear();
    emit historyChanged();
  }
  if (attemptLimit_ != 0) {
    attemptLimit_ = 0;
    emit attemptLimitChanged();
  }
  if (phase_ != Setup) {
    phase_ = Setup;
    emit phaseChanged();
  }
}

// ---------------- статистика ----------------

QVariantMap GameBridge::statsSummary() const {
  const bc::StatsSummary s = bc::statsSummary(stats_, "guess");
  QVariantMap out;
  out[QStringLiteral("played")] = s.played;
  out[QStringLiteral("won")] = s.won;
  out[QStringLiteral("winrate")] = s.winrate;
  out[QStringLiteral("avgAttempts")] = s.avgAttempts;
  return out;
}

QVariantList GameBridge::historyList() const {
  QVariantList out;
  for (auto it = stats_.records.rbegin();
       it != stats_.records.rend() && out.size() < kHistoryCap; ++it) {
    QVariantMap row;
    row[QStringLiteral("won")] = it->won;
    row[QStringLiteral("attempts")] = it->attempts;
    row[QStringLiteral("settings")] = QString::fromStdString(it->settings);
    row[QStringLiteral("isoDate")] = QString::fromStdString(it->isoDate);
    out.append(std::move(row));
  }
  return out;
}

QVariantList GameBridge::recordsList() const {
  QVariantList out;
  out.reserve(static_cast<qsizetype>(stats_.records.size()));
  for (const bc::BestRecord& b : bc::bestRecords(stats_, "guess")) {
    QVariantMap row;
    row[QStringLiteral("settings")] = QString::fromStdString(b.settings);
    row[QStringLiteral("attempts")] = b.attempts;
    row[QStringLiteral("isoDate")] = QString::fromStdString(b.isoDate);
    out.append(std::move(row));
  }
  return out;
}

void GameBridge::clearStats() {
  stats_ = bc::Stats{};  // «Сбросить прогресс» чистит достижения и счётчики (ТЗ 08 + review #18)
  settings_ = store::Settings{};  // и настройки — дефолты (spec-pr-settings)
  store::saveStats(stats_, settings_);  // чистый подписанный файл
  if (tampered_) {
    tampered_ = false;
    emit tamperedChanged();
  }
  emit statsChanged();
  emit achievementsChanged();
  emit volumeChanged();       // UI применит дефолты: слайдер, окно, звук
  emit resolutionChanged();
  emit fullscreenChanged();
}

// ---------------- настройки ----------------

void GameBridge::setVolume(int volume) {
  volume = std::clamp(volume, 0, 100);
  if (volume == settings_.volume)
    return;
  settings_.volume = volume;
  persistSettings();
  emit volumeChanged();
}

void GameBridge::setResolution(const QString& resolution) {
  const std::string wh = resolution.toStdString();
  if (!isPresetResolution(wh) || wh == settings_.resolution)
    return;  // только пресеты, свободный ввод не принимается
  settings_.resolution = wh;
  persistSettings();
  emit resolutionChanged();
}

void GameBridge::setFullscreen(bool on) {
  if (on == settings_.fullscreen)
    return;
  settings_.fullscreen = on;
  persistSettings();
  emit fullscreenChanged();
}

QString GameBridge::rescaleSounds() const {
  return sounds::scaledDir(settings_.volume);
}

void GameBridge::persistSettings() {
  // Та же финальная перезапись, что на конце партии; в tampered состояние
  // файл не пишем (настройки тогда живут только до перезапуска).
  if (!tampered_)
    store::saveStats(stats_, settings_);
}

// ---------------- достижения ----------------

void GameBridge::reportAttempt(bc::EventMode mode) {
  const bc::Feedback& last = game_.history.back();
  bc::AttemptScored ev;
  ev.bulls = last.score.bulls;
  ev.mode = mode;
  ev.digitBulls = lastAttemptBullDigits();
  ++stats_.counters.totalAttempts;  // try_harder — все режимы
  if (mode == bc::EventMode::Single) {
    // марафон считается только по одиночным партиям (ТЗ 08, №7)
    stats_.counters.maxRoundAttempts = std::max(stats_.counters.maxRoundAttempts, attemptsUsed());
  }
  stats_.counters.digitBullMask |= ev.digitBulls;
  grantAchievements(bc::onEvent(stats_.counters, ev));
}

void GameBridge::reportGameWon() {
  bc::GameWon ev;
  ev.attempts = attemptsUsed();
  ev.limit = attemptLimit_;
  ev.repeat = game_.config.allowRepeat;
  const int preset = bc::presetForSettings(game_.config, attemptLimit_);
  ev.presetId = preset >= 0 ? bc::presetByIdx(preset).nameId : "";
  ev.anyCows = hasCows(game_.history);
  grantAchievements(bc::onEvent(stats_.counters, ev));
}

void GameBridge::grantAchievements(const std::vector<bc::AchievementId>& ids) {
  bool any = false;
  for (const bc::AchievementId id : ids) {
    if (!stats_.achievements.emplace(std::string(id), nowIso()).second)
      continue;  // once: id уже в кэше хранилища
    emit achievementUnlocked(QString::fromUtf8(id.data(), static_cast<qsizetype>(id.size())),
                             achievementTitle(id));
    any = true;
  }
  if (any)
    emit achievementsChanged();
}

unsigned GameBridge::lastAttemptBullDigits() const {
  const std::string& guess = game_.history.back().guess;
  unsigned mask = 0;
  for (std::size_t i = 0; i < guess.size() && i < game_.secret.size(); ++i)
    if (guess[i] == game_.secret[i])
      mask |= 1u << static_cast<unsigned>(guess.at(i) - '0');
  return mask;
}

QVariantList GameBridge::achievementsList() const {
  QVariantList out;
  out.reserve(static_cast<qsizetype>(bc::achievementCount()));
  for (std::size_t i = 0; i < bc::achievementCount(); ++i) {
    const bc::AchievementDef& d = bc::achievements()[i];
    QVariantMap row;
    row[QStringLiteral("id")] = QString::fromUtf8(d.id);
    row[QStringLiteral("title")] = QString::fromUtf8(d.title);
    row[QStringLiteral("desc")] = QString::fromUtf8(d.desc);
    const auto it = stats_.achievements.find(d.id);
    row[QStringLiteral("date")] =
        it != stats_.achievements.end() ? QString::fromStdString(it->second) : QString();
    out.append(std::move(row));
  }
  return out;
}

void GameBridge::recordFinishedGame(bool won) {
  // В tampered состоянии файл не трогаем: подделка лечится только clearStats,
  // иначе пасхалка чинила бы сама себя уже на следующем запуске.
  if (tampered_)
    return;
  bc::GameRecord rec;
  rec.mode = "guess";
  const int preset = bc::presetForSettings(game_.config, attemptLimit_);
  if (preset >= 0)
    rec.presetId = bc::presetByIdx(preset).nameId;
  rec.settings = std::to_string(game_.config.length);
  if (game_.config.allowRepeat)
    rec.settings += 'r';
  rec.settings += '/' + std::to_string(attemptLimit_);
  rec.won = won;
  rec.attempts = static_cast<int>(game_.history.size());
  rec.isoDate = nowIso();
  stats_.records.push_back(std::move(rec));
  store::saveStats(stats_, settings_);  // запись только на финал партии, не на ход
  emit statsChanged();
}
