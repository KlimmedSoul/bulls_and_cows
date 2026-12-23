/*
  Координатор игры. Преобразует ввод QML в команды ядра, а результаты ядра в данные для экранов.
  Здесь также связываются завершение партии, выдача достижений и запись прогресса.
*/

#include "gamebridge.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <utility>

#include <QtCore/QDateTime>
#include <QtCore/QVariantMap>

#include "core/hint.hpp"
#include "core/pastuh.hpp"
#include "sounds.hpp"
#include "statsstore.hpp"

namespace 
{
  // Формирует локальную дату с точностью до минуты для результата партии и выдачи награды.
  std::string nowIso() 
  {
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-ddTHH:mm")).toStdString();
  }

  // Ищет заголовок по постоянному ID в каталоге. При отсутствии записи возвращает пустую строку.
  QString achievementTitle(bc::AchievementId id)
  {
    for (std::size_t i = 0; i < bc::achievementCount(); ++i) 
    {
      const bc::AchievementDef& d = bc::achievements()[i];
    
      if (id == d.id) return QString::fromUtf8(d.title);
    }
    return QString();
  }

  // Проверяет все принятые попытки для условия «победить без единой коровы».
  bool hasCows(const std::vector<bc::Feedback>& history) 
  {
    for (const bc::Feedback& f : history) 
    {
      if (f.score.cows > 0) return true;
    }

    return false;
  }

  constexpr const char* const kResolutionPresets[] = {"1024x768", "1280x720", "1366x768", "1600x900", "1920x1080"};

  // Принимает только размеры окна из общего списка поддерживаемых пресетов.
  bool isPresetResolution(const std::string& wh) 
  {
    for (const char* p : kResolutionPresets) 
    {
      if (wh == p) return true;
    }

    return false;
  }

  // Подбирает окончание после «за N». Сначала проверяет особый случай 11–14.
  QString attemptsWord(int n) 
  {
    const int a = n % 100, b = n % 10;

    if (a >= 11 && a <= 14) 
    {
      return QStringLiteral("попыток");
    }

    if (b == 1) 
    {
      return QStringLiteral("попытку");
    }

    if (b >= 2 && b <= 4) 
    {
      return QStringLiteral("попытки");
    }

    return QStringLiteral("попыток");
  }
}

// При ошибке загрузки используем стандартные настройки, пока игрок не сбросит сохранение.
// Генератор создаётся один раз на мост. Сохранение загружается до запуска QML.
// В сеансе настройки, счётчики и записи берутся из полей моста.
GameBridge::GameBridge(QObject* parent): QObject(parent), rng_(std::random_device{}()) 
{
  store::LoadResult saved = store::loadStats();
  stats_ = std::move(saved.stats);
  settings_ = std::move(saved.settings);
  saveInvalid_ = saved.invalid;

  if (saveInvalid_)
  {
    settings_ = store::Settings{};
  } 
  else if (!isPresetResolution(settings_.resolution)) 
  {
    settings_.resolution = "1280x720";
  }
}

// Текущее число принятых попыток равно длине истории ядра.
int GameBridge::attemptsUsed() const noexcept 
{
  return static_cast<int>(game_.history.size());
}

// Преобразуем запись ядра в строки списка с индексом и вердиктом для QML.
// Каждый элемент содержит num, attempt, bulls и cows. Нумерация строк начинается с единицы.
QVariantList GameBridge::history() const 
{
  QVariantList out;
  out.reserve(static_cast<qsizetype>(game_.history.size()));
  int num = 0;
  for (const bc::Feedback& f : game_.history) 
  {
    QVariantMap row;
    row[QStringLiteral("num")] = ++num;
    row[QStringLiteral("attempt")] = QString::fromStdString(f.guess);
    row[QStringLiteral("bulls")] = f.score.bulls;
    row[QStringLiteral("cows")] = f.score.cows;
    out.append(std::move(row));
  }

  return out;
}

// Секрет становится доступен экрану только после окончания партии или раунда.
// Во время игры и передачи устройства свойство возвращает пустую строку.
QString GameBridge::secret() const 
{
  return (phase_ == Won || phase_ == Lost) ? QString::fromStdString(game_.secret) : QString();
}

// Ядро увеличивает счётчик завершённых раундов сразу после результата.
int GameBridge::hotseatRound() const noexcept
{
  return mode_ == Hotseat && (phase_ == Won || phase_ == Lost)
             ? match_.round
             : match_.round + 1;
}

// Возвращает число выигранных раундов каждого игрока.
QVariantList GameBridge::hotseatScore() const 
{
  QVariantList out;
  out << match_.roundWins[0] << match_.roundWins[1];
  return out;
}

// Переводим причины ошибок ядра в сообщения для игрока.
// Проверяет настройки до смены фазы. Пустая строка означает, что партия может начаться.
QString GameBridge::configError(const bc::GameConfig& config) const 
{
  if (bc::isValidGameConfig(config)) 
  {
    return {};
  }
  
  if (config.attemptLimit < 0) 
  {
    return tr("Лимит попыток не может быть отрицательным");
  }
  
  return tr("Длина числа — от 2 до 10");
}

// Преобразует WrongLength, NonDigit и RepeatedDigit в сообщения для полей ввода.
QString GameBridge::sequenceError(const std::string& sequence) const 
{
  switch (bc::checkSequence(sequence, game_.config)) 
  {
    case bc::SequenceError::None:
      return {};

    case bc::SequenceError::WrongLength:
      return tr("Введите %1 цифр").arg(game_.config.length);
      
    case bc::SequenceError::NonDigit:
      return tr("Используйте только цифры");

    case bc::SequenceError::RepeatedDigit:
      return tr("Цифры не должны повторяться");
  }
  return {};
}

// Новый матч начинается с ввода секрета первым игроком. Настройки общие для двух раундов.
// Проверяет параметры, очищает старый матч и задаёт фазу MakerSecret.
// Сигналы свойств отправляются для изменившихся значений формы и истории.
void GameBridge::startMatch(int len, bool repeat, int limit) 
{
  const bc::GameConfig config{len, repeat, limit};
  const QString error = configError(config);

  if (!error.isEmpty()) 
  {
    emit errorOccurred(error);
    return;
  }

  const bc::GameConfig oldConfig = game_.config;
  const bool hadHistory = !game_.history.empty();

  match_ = bc::MatchState{};
  roundText_.clear();
  game_ = bc::GameState{config, {}, {}};
  phase_ = MakerSecret;

  if (hintUsed_) 
  {
    hintUsed_ = false;
    emit hintUsedChanged();
  }

  if (mode_ != Hotseat) 
  {
    mode_ = Hotseat;
    emit modeChanged();
  }

  if (config.length != oldConfig.length) 
  {
    emit lengthChanged();
  }

  if (config.allowRepeat != oldConfig.allowRepeat) 
  {
    emit allowRepeatChanged();
  }

  if (config.attemptLimit != oldConfig.attemptLimit) 
  {
    emit attemptLimitChanged();
  }

  if (hadHistory) {
    emit historyChanged();
  }

  emit hotseatChanged();
  emit phaseChanged();
}

// Проверяем секрет, затем переключаем окно на ширму для передачи устройства.
// Принимает последовательность только в фазе MakerSecret.
// Передаёт проверенный секрет в createGame() и переводит раунд в фазу Veil.
void GameBridge::submitSecret(const QString& secret) 
{
  if (mode_ != Hotseat || phase_ != MakerSecret) 
  {
    emit errorOccurred(tr("Секрет сейчас не вводят"));
    return;
  }

  const std::string sequence = secret.toLatin1().toStdString();
  const QString error = sequenceError(sequence);

  if (!error.isEmpty()) 
  {
    emit errorOccurred(error);
    return;
  }

  try 
  {
    game_ = bc::createGame(game_.config, rng_, sequence);
  } 
  catch (const std::invalid_argument& e) 
  {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }

  emit historyChanged();
  phase_ = Veil;
  emit phaseChanged();
}

// Подтверждает передачу устройства. Разрешает попытки только после экрана Veil.
void GameBridge::beginGuessing() 
{
  if (phase_ != Veil) 
  {
    emit errorOccurred(tr("Передача устройства не идёт"));
    return;
  }

  phase_ = Playing;
  emit phaseChanged();
}

// В матче загадывающий вводит вердикт. Игра проверяет его до записи попытки.
void GameBridge::submitVerdict(const QString& guess, int bulls, int cows) 
{
  if (mode_ != Hotseat || phase_ != Playing) 
  {
    emit errorOccurred(tr("Раунд двух игроков не идёт"));
    return;
  }

  const std::string sequence = guess.toLatin1().toStdString();
  const QString error = sequenceError(sequence);

  if (!error.isEmpty()) 
  {
    emit errorOccurred(error);
    return;
  }

  const int len = game_.config.length;
  if (bulls < 0 || cows < 0 || bulls > len || cows > len - bulls) 
  {
    emit errorOccurred(tr("Вердикт не может быть больше %1 цифр").arg(len));
    return;
  }

  const bc::Score expected = bc::evaluate(game_.secret, sequence, game_.config);
  if (bulls != expected.bulls || cows != expected.cows)
  {
    emit errorOccurred(tr("Вердикт не совпадает. Перепроверьте число быков и коров."));
    return;
  }

  game_.history.push_back(bc::Feedback{sequence, expected});
  std::vector<bc::AchievementId> unlocked;
  reportAttempt(unlocked);

  const bc::GameResult result = bc::gameResult(game_);
  const bool finished = result != bc::GameResult::InProgress;
  if (finished)
  {
    finishHotseatRound(result == bc::GameResult::Won, unlocked);
  }

  const Phase movePhase = phase_;
  saveProgress();
  emit historyChanged();
  if (finished && phase_ == movePhase)
  {
    emit hotseatChanged();
    emit phaseChanged();
  }
  notifyAchievements(unlocked);
}

// Запоминает отгадывающего до смены ролей ядром. Готовит текст о завершённом раунде или матче.
void GameBridge::finishHotseatRound(bool solved, std::vector<bc::AchievementId>& unlocked)
{
  const int guesser = bc::turnIndex(bc::otherTurn(match_.maker));
  const int attempts = attemptsUsed();
  const bc::RoundOutcome outcome = bc::finishRound(match_, solved, attempts);
  const bool matchOver = bc::matchFinished(match_);

  reportRoundFinished(solved, unlocked);

  // Награда и экран результата используют один счёт раундов.
  if (matchOver && outcome.winner >= 0) 
  {
    const bc::MatchWon event{match_.roundWins[outcome.winner]};
    grantAchievements(bc::onEvent(stats_.counters, event), unlocked);
  }

  const QString p1 = tr("Игрок 1");
  const QString p2 = tr("Игрок 2");

  const QString p1gen = tr("Игрока 1");
  const QString p2gen = tr("Игрока 2");

  QString text;

  if (outcome.result == bc::RoundResult::OpponentPending)
  {
    const QString what = solved
               ? tr("%1 угадал за %2 %3").arg(guesser == 0 ? p1 : p2, QString::number(attempts), attemptsWord(attempts))
               : tr("%1 не угадал за %2 %3").arg(guesser == 0 ? p1 : p2, QString::number(attempts), attemptsWord(attempts));
    text = tr("%1. Теперь %2 загадывает, а %3 отгадывает.")
               .arg(what, bc::turnIndex(match_.maker) == 0 ? p1 : p2,bc::turnIndex(match_.maker) == 0 ? p2 : p1);
  } 
  else if (outcome.result == bc::RoundResult::FewerAttempts) 
  {
    text = tr("%1 угадал за %2 %3, %4 — за %5 %6. Матч за %7: меньше попыток.")
               .arg(outcome.winner == 0 ? p1 : p2)
               .arg(match_.attempts[outcome.winner])
               .arg(attemptsWord(match_.attempts[outcome.winner]))
               .arg(outcome.winner == 0 ? p2 : p1)
               .arg(match_.attempts[1 - outcome.winner])
               .arg(attemptsWord(match_.attempts[1 - outcome.winner]))
               .arg(outcome.winner == 0 ? p1gen : p2gen);
  } 
  else if (outcome.result == bc::RoundResult::OpponentMissed) 
  {
    text = tr("%1 угадал, %2 не успел. Матч за %3.")
               .arg(outcome.winner == 0 ? p1 : p2, outcome.winner == 0 ? p2 : p1, outcome.winner == 0 ? p1gen : p2gen);
  } 
  else if (match_.guessed[0]) 
  {
    text = tr("Оба угадали за %1 %2 — ничья.")
               .arg(match_.attempts[0])
               .arg(attemptsWord(match_.attempts[0]));
  } 
  else 
  {
    text = tr("Никто не угадал — ничья.");
  }
  roundText_ = text;

  phase_ = solved ? Won : Lost;
}

// Первый секрет и список попыток очищаются. Итоги прошлого раунда остаются в match_.
// Переход доступен после завершения первого раунда. Возвращает экран ввода секрета для второго игрока.
void GameBridge::nextRound() 
{
  if (mode_ != Hotseat || bc::matchFinished(match_)) 
  {
    emit errorOccurred(tr("Следующего раунда нет"));
    return;
  }

  if (phase_ != Won && phase_ != Lost) 
  {
    emit errorOccurred(tr("Раунд ещё не завершён"));
    return;
  }
  game_.history.clear();
  game_.secret.clear();
  phase_ = MakerSecret;

  emit historyChanged();
  emit hotseatChanged();
  emit phaseChanged();
}

// Проверяет настройки, создаёт случайный секрет, очищает прежнюю историю и сбрасывает подсказку.
// Если вызов пришёл после игры вдвоём, сбрасывает данные матча и возвращает режим Guessing.
void GameBridge::startGame(int len, bool repeat, int limit) 
{
  const bc::GameConfig config{len, repeat, limit};
  const QString error = configError(config);

  if (!error.isEmpty()) 
  {
    emit errorOccurred(error);
    return;
  }

  const bc::GameConfig oldConfig = game_.config;
  const bool hadHistory = !game_.history.empty();
  game_ = bc::createGame(config, rng_);

  if (mode_ != Guessing) 
  {
    match_ = bc::MatchState{};
    roundText_.clear();
    mode_ = Guessing;
    emit modeChanged();
    emit hotseatChanged();
  }

  if (hintUsed_) 
  {
    hintUsed_ = false;
    emit hintUsedChanged();
  }

  if (config.length != oldConfig.length) 
  {
    emit lengthChanged();
  }

  if (config.allowRepeat != oldConfig.allowRepeat) 
  {
    emit allowRepeatChanged();
  }

  if (config.attemptLimit != oldConfig.attemptLimit) 
  {
    emit attemptLimitChanged();
  }

  if (hadHistory) 
  {
    emit historyChanged();
  }

  if (phase_ != Playing) 
  {
    phase_ = Playing;
    emit phaseChanged();
  }
}

// Пресет заполняет форму. GameState создаётся при нажатии «Начать».
// Проверяет индекс и возвращает параметры в карте length, allowRepeat и attemptLimit.
// Для неизвестного индекса возвращает пустую карту.
QVariantMap GameBridge::presetSettings(int index) const 
{
  if (!bc::isValidPresetIdx(index)) 
  {
    return {};
  }

  const bc::GameConfig& config = bc::presetByIdx(index).config;

  return 
  {
      {QStringLiteral("length"), config.length},
      {QStringLiteral("allowRepeat"), config.allowRepeat},
      {QStringLiteral("attemptLimit"), config.attemptLimit},
  };
}

// Сопоставляет текущие значения формы с каталогом. Код -1 означает ручные настройки.
int GameBridge::presetForSettings(int len, bool repeat, int limit) const 
{
  return bc::presetForSettings(bc::GameConfig{len, repeat, limit});
}

// В одиночной игре ядро считает вердикт. Мост обновляет экран, достижения и результат.
// Принимает ввод в активной одиночной партии. После оценки сообщает QML об истории и эмоции пастуха.
// В конце партии добавляет запись прогресса и отправляет сигнал о новой фазе.
void GameBridge::submitGuess(const QString& guess) 
{
  if (phase_ != Playing) 
  {
    emit errorOccurred(tr("Партия не идёт"));
    return;
  }

  if (mode_ == Hotseat) 
  {
    emit errorOccurred(tr("В режиме двух игроков вердикт вводит второй игрок"));
    return;
  }

  const std::string sequence = guess.toLatin1().toStdString();
  const QString error = sequenceError(sequence);

  if (!error.isEmpty())
  {
    emit errorOccurred(error);
    return;
  }

  bc::Score score;
  try
  {
    score = bc::attempt(game_, sequence);
  } 
  catch (const std::invalid_argument& e) 
  {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }

  std::vector<bc::AchievementId> unlocked;
  reportAttempt(unlocked);
  const bc::GameResult result = bc::gameResult(game_);
  const bool finished = result != bc::GameResult::InProgress;
  const bool won = result == bc::GameResult::Won;
  if (finished)
  {
    phase_ = won ? Won : Lost;
    reportRoundFinished(won, unlocked);
    recordFinishedGame(won);
  }

  // Счётчики, результат и награды готовы до того, как подписчики смогут начать другую игру.
  const Phase movePhase = phase_;
  saveProgress();
  emit historyChanged();
  if (finished && phase_ == movePhase)
  {
    emit phaseChanged();
  }
  if (phase_ == movePhase && mode_ == Guessing && !game_.history.empty())
  {
    const bc::Emotion emotion = finished ? bc::reactTo(won) : bc::reactTo(score.bulls, score.cows);
    emit pastuhEmotion(static_cast<int>(emotion));
  }
  if (finished) emit statsChanged();
  notifyAchievements(unlocked);
}

// Допускает одну подсказку в активной одиночной партии и публикует позицию и цифру в hintReady.
void GameBridge::requestHint() 
{
  if (mode_ == Hotseat) 
  {
    emit errorOccurred(tr("Подсказки доступны только в одиночной игре"));
    return;
  }

  if (hintUsed_) 
  {
    emit errorOccurred(tr("Подсказка уже использована"));
    return;
  }

  if (phase_ != Playing) 
  {
    emit errorOccurred(tr("Сейчас не время"));
    return;
  }

  const bc::Hint hint = bc::makeHint(game_, rng_);
  hintUsed_ = true;
  // В интерфейсе первая позиция обозначается числом 1.
  emit hintReady(hint.index + 1, hint.digit);
  emit hintUsedChanged();
}

// Возвращает интерфейс в Setup, очищает историю, лимит и флаг подсказки.
// Очищает секрет игры и при выходе из матча сбрасывает роли.
void GameBridge::reset() 
{
  game_.secret.clear();

  if (hintUsed_) 
  {
    hintUsed_ = false;
    emit hintUsedChanged();
  }

  if (mode_ != Guessing) 
  {
    match_ = bc::MatchState{};
    roundText_.clear();
    mode_ = Guessing;

    emit modeChanged();
    emit hotseatChanged();
  }

  if (!game_.history.empty()) 
  {
    game_.history.clear();
    emit historyChanged();
  }

  if (game_.config.attemptLimit != 0) 
  {
    game_.config.attemptLimit = 0;
    emit attemptLimitChanged();
  }

  if (phase_ != Setup) 
  {
    phase_ = Setup;
    emit phaseChanged();
  }
}

// ---------------- статистика ----------------

// Запрашивает в ядре сводку по записям guess и переводит поля результата в карту для QML.
QVariantMap GameBridge::statsSummary() const 
{
  const bc::StatsSummary s = bc::statsSummary(stats_, "guess");
  QVariantMap out;

  out[QStringLiteral("played")] = s.played;
  out[QStringLiteral("won")] = s.won;
  out[QStringLiteral("winrate")] = s.winrate;
  out[QStringLiteral("avgAttempts")] = s.avgAttempts;

  return out;
}

// Для экрана берём до 50 последних записей. Новые партии идут первыми.
// Возвращает дату, ключ настроек, результат и число ходов для каждой видимой записи.
QVariantList GameBridge::historyList() const 
{
  QVariantList out;
  for (auto it = stats_.records.rbegin(); it != stats_.records.rend() && out.size() < kHistoryCap; ++it) {
    QVariantMap row;

    row[QStringLiteral("won")] = it->won;
    row[QStringLiteral("attempts")] = it->attempts;
    row[QStringLiteral("settings")] = QString::fromStdString(it->settings);
    row[QStringLiteral("isoDate")] = QString::fromStdString(it->isoDate);

    out.append(std::move(row));
  }

  return out;
}

// Преобразует рекорды, вычисленные ядром из побед, в строки вкладки рекордов.
QVariantList GameBridge::recordsList() const 
{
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

// Сначала записываем пустое сохранение. Сбрасываем состояние в памяти после успешной записи.
// После успешной записи пустого профиля снимает флаг saveInvalid и обновляет все связанные свойства QML.
void GameBridge::clearStats() 
{
  if (!store::saveStats({}, {})) 
  {
    emit saveFailed(tr("Не удалось сбросить прогресс. Проверьте доступ к файлу сохранения."));
    return;
  }

  stats_ = bc::Stats{};
  settings_ = store::Settings{};

  if (saveInvalid_)
  {
    saveInvalid_ = false;
    emit saveInvalidChanged();
  }

  emit statsChanged();
  emit achievementsChanged();
  emit volumeChanged();
  emit resolutionChanged();
  emit fullscreenChanged();
}

// ---------------- настройки ----------------

// Приводит громкость к 0–100. При изменении записывает настройки и запускает подготовку звука через QML.
void GameBridge::setVolume(int volume) 
{
  volume = std::clamp(volume, 0, 100);

  if (volume == settings_.volume) return;

  settings_.volume = volume;

  saveProgress();
  emit volumeChanged();
}

// Сохраняет выбранный размер из списка пресетов. Main.qml применяет его после resolutionChanged.
void GameBridge::setResolution(const QString& resolution) 
{
  const std::string wh = resolution.toStdString();
  if (!isPresetResolution(wh) || wh == settings_.resolution) return;

  settings_.resolution = wh;
  saveProgress();
  emit resolutionChanged();
}

// Сохраняет флаг полноэкранного режима. Переключение окна выполняет Main.qml.
void GameBridge::setFullscreen(bool on) 
{
  if (on == settings_.fullscreen) return;

  settings_.fullscreen = on;
  saveProgress();
  emit fullscreenChanged();
}

// Возвращает временный каталог WAV для текущей громкости или пустую строку при ошибке подготовки.
QString GameBridge::rescaleSounds() const 
{
  return sounds::scaledDir(settings_.volume);
}

/*
  Сохраняем после каждой принятой попытки и изменения настроек.
  При ошибке загрузки обычная запись приостанавливается до явного сброса.
*/
// Передаёт данные текущего сеанса хранилищу. При ошибке записи отправляет saveFailed.
void GameBridge::saveProgress() 
{
  if (!saveInvalid_ && !store::saveStats(stats_, settings_))
  {
    emit saveFailed(tr("Не удалось сохранить данные. Проверьте доступ к файлу сохранения."));
  }
}

// ---------------- достижения ----------------

// Обновляем накопительные счётчики до проверки условий достижений.
void GameBridge::reportAttempt(std::vector<bc::AchievementId>& unlocked)
{
  const bc::Feedback& last = game_.history.back();
  const bc::AttemptScored event{last.score.bulls};

  if (stats_.counters.totalAttempts < std::numeric_limits<int>::max())
  {
    ++stats_.counters.totalAttempts;
  }
  stats_.counters.digitBullMask |= lastAttemptBullDigits();

  grantAchievements(bc::onEvent(stats_.counters, event), unlocked);
}

// Собирает данные для наград за завершённую партию и за победу.
void GameBridge::reportRoundFinished(bool won, std::vector<bc::AchievementId>& unlocked)
{
  bc::RoundFinished event;

  event.solo = mode_ == Guessing;
  event.won = won;
  event.attempts = attemptsUsed();
  event.limit = game_.config.attemptLimit;
  event.repeat = game_.config.allowRepeat;

  const int preset = bc::presetForSettings(game_.config);
  event.presetId = preset >= 0 ? bc::presetByIdx(preset).nameId : "";
  event.anyCows = hasCows(game_.history);

  if (event.solo)
  {
    stats_.counters.maxRoundAttempts = std::max(stats_.counters.maxRoundAttempts, event.attempts);
  }
  grantAchievements(bc::onEvent(event), unlocked);
}

// Только новые записи получают дату и попадают в список уведомлений.
void GameBridge::grantAchievements(const std::vector<bc::AchievementId>& ids,
                                  std::vector<bc::AchievementId>& unlocked)
{
  for (const bc::AchievementId id : ids) 
  {
    if (stats_.achievements.emplace(std::string(id), nowIso()).second)
    {
      unlocked.push_back(id);
    }
  }
}

void GameBridge::notifyAchievements(const std::vector<bc::AchievementId>& unlocked)
{
  if (unlocked.empty()) return;

  emit achievementsChanged();
  for (const bc::AchievementId id : unlocked)
  {
    if (stats_.achievements.find(std::string(id)) != stats_.achievements.end())
    {
      emit achievementUnlocked(achievementTitle(id));
    }
  }
}

// Один бит соответствует одной цифре, совпавшей с секретом на своей позиции.
// Сравнивает последнюю строку с секретом по позициям. Используется для счётчика «Коллекционер».
unsigned GameBridge::lastAttemptBullDigits() const {
  const std::string& guess = game_.history.back().guess;
  unsigned mask = 0;

  for (std::size_t i = 0; i < guess.size() && i < game_.secret.size(); ++i) 
  {
    if (guess[i] == game_.secret[i]) 
    {
      mask |= 1u << static_cast<unsigned>(guess.at(i) - '0');
    }
  }

  return mask;
}

// Объединяет видимый каталог наград с сохранёнными датами. Пустая дата обозначает закрытую награду.
QVariantList GameBridge::achievementsList() const 
{
  QVariantList out;
  out.reserve(static_cast<qsizetype>(bc::achievementCount()));

  for (std::size_t i = 0; i < bc::achievementCount(); ++i) 
  {
    const bc::AchievementDef& d = bc::achievements()[i];
    QVariantMap row;

    row[QStringLiteral("id")] = QString::fromUtf8(d.id);
    row[QStringLiteral("title")] = QString::fromUtf8(d.title);

    const auto it = stats_.achievements.find(d.id);

    row[QStringLiteral("date")] = it != stats_.achievements.end() ? QString::fromStdString(it->second) : QString();
    out.append(std::move(row));
  }

  return out;
}

// Добавляет в профиль текущего сеанса результат с режимом guess и ключом вида 4/10 или 6r/12.
void GameBridge::recordFinishedGame(bool won)
{
  bc::GameRecord record;
  record.mode = "guess";

  const int preset = bc::presetForSettings(game_.config);

  if (preset >= 0) 
  {
    record.presetId = bc::presetByIdx(preset).nameId;
  }

  // Ключ настроек объединяет одинаковые правила в таблице рекордов.
  record.settings = std::to_string(game_.config.length);

  if (game_.config.allowRepeat) 
  {
    record.settings += 'r';
  }

  record.settings += '/' + std::to_string(game_.config.attemptLimit);
  record.won = won;
  record.attempts = attemptsUsed();
  record.isoDate = nowIso();
  
  stats_.records.push_back(std::move(record));
}
