/*
  Интерфейс между QML и C++. Здесь перечислены команды, свойства и сигналы игры.
  GameBridge владеет состоянием партии, матча, прогресса и настроек текущего сеанса.
*/

#pragma once

#include <random>
#include <string>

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

  explicit GameBridge(QObject* parent = nullptr);

  enum Phase phase() const noexcept { return phase_; }
  enum Mode mode() const noexcept { return mode_; }
  int length() const noexcept { return game_.config.length; }
  bool allowRepeat() const noexcept { return game_.config.allowRepeat; }
  int attemptLimit() const noexcept { return game_.config.attemptLimit; }
  int attemptsUsed() const noexcept;
  QVariantList history() const;
  QString secret() const;
  int presetCount() const noexcept { return bc::presetCount(); }
  bool hintUsed() const noexcept { return hintUsed_; }
  int hotseatRound() const noexcept { return match_.round + 1; }
  int hotseatMaker() const noexcept { return bc::turnIndex(match_.maker); }
  QVariantList hotseatScore() const;
  bool matchOver() const noexcept { return bc::matchFinished(match_); }
  QString roundResultText() const { return roundText_; }
  bool tampered() const noexcept { return tampered_; }
  QVariantMap statsSummary() const;
  QVariantList historyList() const;
  QVariantList recordsList() const;
  QVariantList achievementsList() const;

  int volume() const noexcept { return settings_.volume; }
  QString resolution() const { return QString::fromStdString(settings_.resolution); }
  bool fullscreen() const noexcept { return settings_.fullscreen; }

  // Q_INVOKABLE делает команды доступными обработчикам кнопок и полей QML.
  Q_INVOKABLE void startGame(int len, bool repeat, int limit);
  Q_INVOKABLE void startMatch(int len, bool repeat, int limit);
  Q_INVOKABLE void submitSecret(const QString& secret);
  Q_INVOKABLE void beginGuessing();
  Q_INVOKABLE void submitVerdict(const QString& guess, int bulls, int cows);
  Q_INVOKABLE void nextRound();
  Q_INVOKABLE QVariantMap presetSettings(int index) const;
  Q_INVOKABLE int presetForSettings(int len, bool repeat, int limit) const;
  Q_INVOKABLE void submitGuess(const QString& guess);
  Q_INVOKABLE void requestHint();
  Q_INVOKABLE void reset();
  Q_INVOKABLE void clearStats();

  Q_INVOKABLE void setVolume(int volume);
  Q_INVOKABLE void setResolution(const QString& resolution);
  Q_INVOKABLE void setFullscreen(bool on);
  Q_INVOKABLE QString rescaleSounds() const;

 signals:
  void phaseChanged();
  void lengthChanged();
  void allowRepeatChanged();
  void attemptLimitChanged();
  void historyChanged();
  void errorOccurred(const QString& message);
  void saveFailed(const QString& message);
  void hintUsedChanged();
  void hintReady(int position, int digit);
  void tamperedChanged();
  void statsChanged();
  void modeChanged();
  void hotseatChanged();
  void roundEnded(int winner, const QString& text);
  void achievementUnlocked(const QString& id, const QString& title);
  void achievementsChanged();
  void pastuhEmotion(int emotion);
  void volumeChanged();
  void resolutionChanged();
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
  Q_PROPERTY(int presetCount READ presetCount CONSTANT)
  Q_PROPERTY(bool tampered READ tampered NOTIFY tamperedChanged)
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

  void recordFinishedGame(bool won);
  QString configError(const bc::GameConfig& config) const;
  QString sequenceError(const std::string& sequence) const;
  void finishHotseatRound(bool guessed);
  void grantAchievements(const std::vector<bc::AchievementId>& ids);
  void reportAttempt(bc::EventMode mode);
  void reportGameWon();
  unsigned lastAttemptBullDigits() const;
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
  bool tampered_ = false;
};
