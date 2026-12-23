/*
  Интерфейс между QML и C++. Здесь перечислены команды, свойства и сигналы игры.
  GameBridge владеет состоянием партии, матча, прогресса и настроек текущего сеанса.
*/

#pragma once

#include <random>
#include <string>
#include <vector>

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariantList>
#include <QtCore/QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

#include "core/achievements.hpp"
#include "core/game.hpp"
#include "core/match.hpp"
#include "core/presets.hpp"
#include "core/stats.hpp"
#include "statsstore.hpp"

class GameBridge : public QObject 
{
  Q_OBJECT
  QML_ELEMENT

 public:
  // Фаза определяет, какой ввод сейчас допустим и какой экран показывает Main.qml.
  enum Phase { Setup, Playing, Won, Lost, MakerSecret, Veil };
  Q_ENUM(Phase)

  enum Mode { Guessing, Hotseat };
  Q_ENUM(Mode)

  // Создаёт генератор и загружает состояние профиля перед показом окна.
  explicit GameBridge(QObject* parent = nullptr);

  // Текущая фаза управляет переходами между страницами.
  enum Phase phase() const noexcept { return phase_; }
  // Режим определяет, кто загадывает и кто вводит вердикт.
  enum Mode mode() const noexcept { return mode_; }
  // Количество цифр в активной партии.
  int length() const noexcept { return game_.config.length; }
  // Разрешены ли повторяющиеся цифры в текущем секрете и попытках.
  bool allowRepeat() const noexcept { return game_.config.allowRepeat; }
  // Максимум попыток, ноль означает игру без лимита.
  int attemptLimit() const noexcept { return game_.config.attemptLimit; }
  // Количество принятых попыток текущего раунда или партии.
  int attemptsUsed() const noexcept;
  // Строки текущей игры в порядке поступления.
  QVariantList history() const;
  // Секрет для экрана результата. Во время игры возвращает пустую строку.
  QString secret() const;
  // Показывает, была ли уже выдана подсказка в этой партии.
  bool hintUsed() const noexcept { return hintUsed_; }
  // Номер текущего или только что завершённого раунда, начиная с единицы.
  int hotseatRound() const noexcept;
  // Индекс загадывающего игрока, начиная с нуля.
  int hotseatMaker() const noexcept { return bc::turnIndex(match_.maker); }
  // Очки обоих игроков в порядке их индексов.
  QVariantList hotseatScore() const;
  // Показывает, сыграны ли оба раунда.
  bool matchOver() const noexcept { return bc::matchFinished(match_); }
  // Текст последнего результата для плашки матча.
  QString roundResultText() const { return roundText_; }
  // Состояние ошибки чтения или проверки профиля.
  bool saveInvalid() const noexcept { return saveInvalid_; }
  // Сводные показатели по одиночным партиям.
  QVariantMap statsSummary() const;
  // Список последних завершённых одиночных партий.
  QVariantList historyList() const;
  // Лучшие победы по комбинациям настроек.
  QVariantList recordsList() const;
  // Каталог видимых наград со временем открытия.
  QVariantList achievementsList() const;

  // Громкость звука в процентах.
  int volume() const noexcept { return settings_.volume; }
  // Настроенный размер окна в виде строки ширина x высота.
  QString resolution() const { return QString::fromStdString(settings_.resolution); }
  // Запрошен ли полноэкранный режим.
  bool fullscreen() const noexcept { return settings_.fullscreen; }

  // Q_INVOKABLE делает команды доступными обработчикам кнопок и полей QML.
  // Начинает одиночную партию со случайным секретом.
  Q_INVOKABLE void startGame(int len, bool repeat, int limit);
  // Начинает матч с первым игроком в роли загадывающего.
  Q_INVOKABLE void startMatch(int len, bool repeat, int limit);
  // Принимает секрет загадывающего и открывает ширму.
  Q_INVOKABLE void submitSecret(const QString& secret);
  // Закрывает ширму по команде отгадывающего и разрешает ввод.
  Q_INVOKABLE void beginGuessing();
  // Принимает попытку и вердикт загадывающего после проверки границ.
  Q_INVOKABLE void submitVerdict(const QString& guess, int bulls, int cows);
  // Очищает текущий раунд и запускает ввод секрета для второго раунда.
  Q_INVOKABLE void nextRound();
  // Даёт значения готового пресета для формы настройки.
  Q_INVOKABLE QVariantMap presetSettings(int index) const;
  // Возвращает точный индекс совпавшего пресета или -1.
  Q_INVOKABLE int presetForSettings(int len, bool repeat, int limit) const;
  // Принимает попытку и считает вердикт в одиночном режиме.
  Q_INVOKABLE void submitGuess(const QString& guess);
  // Выдаёт цифру и позицию для единственной подсказки.
  Q_INVOKABLE void requestHint();
  // Возвращает навигацию в Setup и завершает текущий сеанс игры.
  Q_INVOKABLE void reset();
  // Создаёт пустое сохранение и возвращает настройки по умолчанию.
  Q_INVOKABLE void clearStats();

  // Меняет громкость, сохраняет настройки и уведомляет интерфейс.
  Q_INVOKABLE void setVolume(int volume);
  // Принимает разрешение из списка допустимых размеров.
  Q_INVOKABLE void setResolution(const QString& resolution);
  // Сохраняет выбор между оконным и полноэкранным режимами.
  Q_INVOKABLE void setFullscreen(bool on);
  // Готовит временные WAV для нового уровня громкости.
  Q_INVOKABLE QString rescaleSounds() const;

 signals:
  // Уведомляет страницы о смене фазы, а также о доступности секрета.
  void phaseChanged();
  // Обновляет длину полей ввода при старте игры.
  void lengthChanged();
  // Обновляет подсказки формы при смене правила повторов.
  void allowRepeatChanged();
  // Обновляет счётчик и полосу попыток.
  void attemptLimitChanged();
  // Обновляет список попыток и количество использованных ходов.
  void historyChanged();
  // Передаёт текст ошибки ввода на активный экран.
  void errorOccurred(const QString& message);
  // Передаёт отказ записи в общее всплывающее сообщение.
  void saveFailed(const QString& message);
  // Управляет доступностью кнопки подсказки.
  void hintUsedChanged();
  // Передаёт цифру и позицию, начиная с единицы.
  void hintReady(int position, int digit);
  // Обновляет сообщение о проблеме с сохранением.
  void saveInvalidChanged();
  // Обновляет сводку, историю и рекорды.
  void statsChanged();
  // Переключает элементы интерфейса одиночной игры и матча.
  void modeChanged();
  // Обновляет данные раунда, роли, счёт и итог матча.
  void hotseatChanged();
  // Передаёт заголовок только что открытой награды.
  void achievementUnlocked(const QString& title);
  // Обновляет вкладку с наградами.
  void achievementsChanged();
  // Передаёт индекс из bc::Emotion для выбора изображения.
  void pastuhEmotion(int emotion);
  // Сообщает об изменении громкости регулятору и таймеру обработки WAV.
  void volumeChanged();
  // Сообщает окну о новом размере.
  void resolutionChanged();
  // Сообщает окну о смене полноэкранного режима.
  void fullscreenChanged();

 private:
  // Свойства доступны для привязок QML. Сигнал NOTIFY обновляет привязку при изменении.
  Q_PROPERTY(Phase phase READ phase NOTIFY phaseChanged)
  Q_PROPERTY(Mode mode READ mode NOTIFY modeChanged)
  Q_PROPERTY(int length READ length NOTIFY lengthChanged)
  Q_PROPERTY(bool allowRepeat READ allowRepeat NOTIFY allowRepeatChanged)
  Q_PROPERTY(int attemptLimit READ attemptLimit NOTIFY attemptLimitChanged)
  Q_PROPERTY(int attemptsUsed READ attemptsUsed NOTIFY historyChanged)
  Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
  Q_PROPERTY(QString secret READ secret NOTIFY phaseChanged)
  Q_PROPERTY(bool hintUsed READ hintUsed NOTIFY hintUsedChanged)
  Q_PROPERTY(bool saveInvalid READ saveInvalid NOTIFY saveInvalidChanged)
  Q_PROPERTY(QVariantMap statsSummary READ statsSummary NOTIFY statsChanged)
  Q_PROPERTY(QVariantList historyList READ historyList NOTIFY statsChanged)
  Q_PROPERTY(QVariantList recordsList READ recordsList NOTIFY statsChanged)
  Q_PROPERTY(QVariantList achievementsList READ achievementsList NOTIFY achievementsChanged)
  Q_PROPERTY(int hotseatRound READ hotseatRound NOTIFY hotseatChanged)
  Q_PROPERTY(int hotseatMaker READ hotseatMaker NOTIFY hotseatChanged)
  Q_PROPERTY(QVariantList hotseatScore READ hotseatScore NOTIFY hotseatChanged)
  Q_PROPERTY(bool matchOver READ matchOver NOTIFY hotseatChanged)
  Q_PROPERTY(QString roundResultText READ roundResultText NOTIFY hotseatChanged)
  Q_PROPERTY(int volume READ volume NOTIFY volumeChanged)
  Q_PROPERTY(QString resolution READ resolution NOTIFY resolutionChanged)
  Q_PROPERTY(bool fullscreen READ fullscreen NOTIFY fullscreenChanged)

  static constexpr qsizetype kHistoryCap = 50;

  // Добавляет одиночный результат к прогрессу.
  void recordFinishedGame(bool won);
  // Преобразует ошибку настроек в сообщение для формы.
  QString configError(const bc::GameConfig& config) const;
  // Преобразует ошибку цифровой строки в сообщение для поля ввода.
  QString sequenceError(const std::string& sequence) const;
  // Фиксирует результат раунда, меняет роль и готовит итог.
  void finishHotseatRound(bool guessed, std::vector<bc::AchievementId>& unlocked);
  // Записывает новые награды с датой. Сигналы отправляются после обработки хода.
  void grantAchievements(const std::vector<bc::AchievementId>& ids,
                         std::vector<bc::AchievementId>& unlocked);
  // Обновляет список достижений и показывает награды, оставшиеся в профиле.
  void notifyAchievements(const std::vector<bc::AchievementId>& unlocked);
  // Заполняет счётчики и проверяет награды после попытки.
  void reportAttempt(std::vector<bc::AchievementId>& unlocked);
  // Проверяет награды, которые выдаются после завершения партии или раунда.
  void reportRoundFinished(bool won, std::vector<bc::AchievementId>& unlocked);
  // Возвращает битовую маску цифр последней попытки, которые совпали на своей позиции.
  unsigned lastAttemptBullDigits() const;
  // Запрашивает запись текущего профиля и сообщает о сбое.
  void saveProgress();

  // game_ относится к одной партии или раунду. match_ хранит итоги обоих раундов.
  bc::GameState game_;
  bc::MatchState match_;
  std::mt19937 rng_;
  enum Phase phase_ = Setup;
  enum Mode mode_ = Guessing;
  QString roundText_;
  bool hintUsed_ = false;
  bc::Stats stats_;
  store::Settings settings_;
  bool saveInvalid_ = false;
};
