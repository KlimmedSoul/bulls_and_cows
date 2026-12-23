/*
  Координатор игры. Преобразует ввод QML в команды ядра, а результаты ядра в данные для экранов.
  Здесь также связываются завершение партии, выдача достижений и запись прогресса.
*/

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

// При запуске читаем сохранение. Ошибка загрузки включает состояние tampered.
// Генератор создаётся один раз на мост. Сохранение загружается до запуска QML.
// В сеансе настройки, счётчики и записи берутся из полей моста.
GameBridge::GameBridge(QObject* parent): QObject(parent), rng_(std::random_device{}()) 
{
  store::LoadResult saved = store::loadStats();
  stats_ = std::move(saved.stats);
  settings_ = std::move(saved.settings);
  tampered_ = saved.tampered;

  if (tampered_) 
  {
    settings_ = store::Settings{};
    grantAchievements(bc::onEvent(stats_.counters, bc::SaveTampered{}));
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

// Возвращает пару очков в фиксированном порядке: игрок 1, игрок 2.
QVariantList GameBridge::hotseatScore() const 
{
  QVariantList out;
  out << match_.wins[0] << match_.wins[1];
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
  phase_ = MakerSecret;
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

// В матче вердикт вводит загадывающий игрок. После записи ядро проверяет победу и лимит.
// Проверяет последовательность и допустимый диапазон быков и коров.
// Добавляет переданный игроком вердикт в историю и проверяет итог раунда.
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

  game_.history.push_back(bc::Feedback{sequence, bc::Score{bulls, cows}});
  emit historyChanged();
  reportAttempt(bc::EventMode::Hotseat);

  const bc::GameResult result = bc::gameResult(game_);
  if (result != bc::GameResult::InProgress) 
  {
    finishHotseatRound(result == bc::GameResult::Won);
  }
}

// Запоминает отгадывающего до смены ролей ядром. Готовит текст о завершённом раунде или матче.
// После второго раунда сохраняет накопленные счётчики и достижения.
void GameBridge::finishHotseatRound(bool solved) 
{
  const int guesser = bc::turnIndex(bc::otherTurn(match_.maker));
  const int attempts = attemptsUsed();
  const bc::RoundOutcome outcome = bc::finishRound(match_, solved, attempts);
  const bool matchOver = bc::matchFinished(match_);

  if (solved) 
  {
    reportGameWon();
  }

  // Для достижения считаются взятые раунды. Угаданный секрет даёт раунд тому, кто отгадывал.
  if (matchOver && outcome.winner >= 0) 
  {
    const int loser = outcome.winner == 0 ? 1 : 0;
    const bc::MatchWon event
    {
      match_.guessed[outcome.winner] + (match_.guessed[loser] ? 0 : 1)
    };

    grantAchievements(bc::onEvent(stats_.counters, event));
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

  if (matchOver) 
  {
    saveProgress();
  }

  emit hotseatChanged();
  emit phaseChanged();
  emit roundEnded(outcome.winner, text);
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

  try 
  {
    bc::attempt(game_, sequence);
  } 
  catch (const std::invalid_argument& e) 
  {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }

  emit historyChanged();

  reportAttempt(bc::EventMode::Single);
  const bc::Score& s = game_.history.back().score;
  emit pastuhEmotion(static_cast<int>(bc::reactTo(s.bulls, s.cows)));

  const bc::GameResult result = bc::gameResult(game_);

  if (result != bc::GameResult::InProgress) 
  {
    const bool won = result == bc::GameResult::Won;
    phase_ = won ? Won : Lost;
    emit pastuhEmotion(static_cast<int>(bc::reactTo(won)));

    if (won) 
    {
      reportGameWon();
    }

    // Сохраняем итог до уведомления экрана о завершении партии.
    recordFinishedGame(won);
    emit phaseChanged();
  }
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

  hintUsed_ = true;

  emit hintUsedChanged();
  const bc::Hint hint = bc::makeHint(game_, rng_);
  // В интерфейсе первая позиция обозначается числом 1.
  emit hintReady(hint.index + 1, hint.digit);
}

// Возвращает интерфейс в Setup, очищает историю, лимит и флаг подсказки.
// При выходе из матча сбрасывает роли и удаляет секрет раунда.
void GameBridge::reset() 
{
  if (hintUsed_) 
  {
    hintUsed_ = false;
    emit hintUsedChanged();
  }

  if (mode_ != Guessing) 
  {
    match_ = bc::MatchState{};
    roundText_.clear();
    game_.secret.clear();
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
// После успешной записи пустого профиля снимает флаг tampered и обновляет все связанные свойства QML.
void GameBridge::clearStats() 
{
  if (!store::saveStats({}, {})) 
  {
    emit saveFailed(tr("Не удалось сбросить прогресс. Проверьте доступ к файлу сохранения."));
    return;
  }

  stats_ = bc::Stats{};
  settings_ = store::Settings{};

  if (tampered_) 
  {
    tampered_ = false;
    emit tamperedChanged();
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
  Сохраняем после одиночной партии, второго раунда матча и изменения настроек.
  При ошибке загрузки обычная запись приостанавливается до явного сброса.
*/
// Передаёт данные текущего сеанса хранилищу. При ошибке записи отправляет saveFailed.
void GameBridge::saveProgress() 
{
  if (!tampered_ && !store::saveStats(stats_, settings_)) 
  {
    emit saveFailed(tr("Не удалось сохранить данные. Проверьте доступ к файлу сохранения."));
  }
}

// ---------------- достижения ----------------

// Обновляем накопительные счётчики до проверки условий достижений.
// Считает попытки в обоих режимах, максимальную длину серии в одиночном и маску совпавших цифр.
// Затем проверяет награды с учётом уже обновлённых счётчиков.
void GameBridge::reportAttempt(bc::EventMode mode) 
{
  const bc::Feedback& last = game_.history.back();
  bc::AttemptScored event;

  event.bulls = last.score.bulls;
  event.mode = mode;
  event.digitBulls = lastAttemptBullDigits();
  ++stats_.counters.totalAttempts;

  if (mode == bc::EventMode::Single) 
  {
    stats_.counters.maxRoundAttempts = std::max(stats_.counters.maxRoundAttempts, attemptsUsed());
  }
  stats_.counters.digitBullMask |= event.digitBulls;

  grantAchievements(bc::onEvent(stats_.counters, event));
}

// Собирает число попыток, лимит, режим повторов, пресет и признак коров для события GameWon.
void GameBridge::reportGameWon() 
{
  bc::GameWon event;

  event.attempts = attemptsUsed();
  event.limit = game_.config.attemptLimit;
  event.repeat = game_.config.allowRepeat;

  const int preset = bc::presetForSettings(game_.config);
  event.presetId = preset >= 0 ? bc::presetByIdx(preset).nameId : "";
  event.anyCows = hasCows(game_.history);

  grantAchievements(bc::onEvent(stats_.counters, event));
}

// Добавляем дату новой награды и сообщаем о ней QML один раз.
// Хранит награды в карте по ID. Только новые записи получают дату и вызывают уведомление.
void GameBridge::grantAchievements(const std::vector<bc::AchievementId>& ids)
{
  bool any = false;

  for (const bc::AchievementId id : ids) 
  {
    if (!stats_.achievements.emplace(std::string(id), nowIso()).second) continue;

    emit achievementUnlocked(QString::fromUtf8(id.data(), static_cast<qsizetype>(id.size())), achievementTitle(id));
    any = true;
  }

  if (any) emit achievementsChanged();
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
    row[QStringLiteral("desc")] = QString::fromUtf8(d.desc);

    const auto it = stats_.achievements.find(d.id);

    row[QStringLiteral("date")] = it != stats_.achievements.end() ? QString::fromStdString(it->second) : QString();
    out.append(std::move(row));
  }

  return out;
}

// Записывает результат одиночной партии с режимом guess и ключом вида 4/10 или 6r/12.
// После записи уведомляет экран прогресса через statsChanged.
void GameBridge::recordFinishedGame(bool won) 
{
  if (tampered_) 
  {
    return;
  }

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
  saveProgress();
  emit statsChanged();
}
