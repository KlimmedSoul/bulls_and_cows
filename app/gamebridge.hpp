#pragma once

#include <random>

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

#include "core/game.hpp"

/// Адаптер bc:: ядра для QML: игровой логики здесь нет, только вызовы ядра.
/// Секрет наружу не отдаётся до конца партии: secret() пуст в Setup/Playing,
/// раскрыт в Won и Lost.
class GameBridge : public QObject {
  Q_OBJECT
  QML_ELEMENT
 public:
  enum Phase { Setup, Playing, Won, Lost };
  Q_ENUM(Phase)

  explicit GameBridge(QObject* parent = nullptr);

  enum Phase phase() const noexcept { return phase_; }
  int length() const noexcept { return game_.config.length; }
  bool allowRepeat() const noexcept { return game_.config.allowRepeat; }
  int attemptLimit() const noexcept { return attemptLimit_; }
  int attemptsUsed() const noexcept;
  QVariantList history() const;
  QString secret() const;

  Q_INVOKABLE void startGame(int len, bool repeat, int limit);
  Q_INVOKABLE void submitGuess(const QString& guess);
  Q_INVOKABLE void reset();

 signals:
  void phaseChanged();
  void lengthChanged();
  void allowRepeatChanged();
  void attemptLimitChanged();
  void historyChanged();
  void errorOccurred(const QString& message);

 private:
  Q_PROPERTY(Phase phase READ phase NOTIFY phaseChanged)
  Q_PROPERTY(int length READ length NOTIFY lengthChanged)
  Q_PROPERTY(bool allowRepeat READ allowRepeat NOTIFY allowRepeatChanged)
  Q_PROPERTY(int attemptLimit READ attemptLimit NOTIFY attemptLimitChanged)
  Q_PROPERTY(int attemptsUsed READ attemptsUsed NOTIFY historyChanged)
  Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
  Q_PROPERTY(QString secret READ secret NOTIFY phaseChanged)

  bc::GameState game_;  // единственный источник истории попыток
  std::mt19937 rng_;
  enum Phase phase_ = Setup;
  int attemptLimit_ = 0;
};
