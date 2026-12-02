#pragma once

#include <random>

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

#include "core/game.hpp"
#include "core/presets.hpp"

/// Адаптер bc:: ядра для QML: игровой логики здесь нет, только вызовы ядра.
/// Единственный режим — отгадывание: secret() пуст в Setup/Playing,
/// раскрыт в Won и Lost.
class GameBridge : public QObject {
  Q_OBJECT
  QML_ELEMENT
 public:
  enum Phase { Setup, Playing, Won, Lost };
  Q_ENUM(Phase)
  // Единственный режим; enum сохранён — на него есть QML-ссылки (GameBridge.Mode).
  enum Mode { Guessing };
  Q_ENUM(Mode)

  explicit GameBridge(QObject* parent = nullptr);

  enum Phase phase() const noexcept { return phase_; }
  enum Mode mode() const noexcept { return Mode::Guessing; }
  int length() const noexcept { return game_.config.length; }
  bool allowRepeat() const noexcept { return game_.config.allowRepeat; }
  int attemptLimit() const noexcept { return attemptLimit_; }
  int attemptsUsed() const noexcept;
  QVariantList history() const;
  QString secret() const;
  int presetCount() const noexcept { return bc::presetCount(); }
  bool hintUsed() const noexcept { return hintUsed_; }

  Q_INVOKABLE void startGame(int len, bool repeat, int limit);
  /// Применить пресет к настройкам (len/repeat/limit) БЕЗ старта партии:
  /// пресет — быстрый ввод, старт по-прежнему startGame.
  Q_INVOKABLE void applyPreset(int idx);
  /// Индекс пресета, точно совпадающего с настройками, или -1 (подсветка).
  Q_INVOKABLE int presetForSettings(int len, bool repeat, int limit) const;
  Q_INVOKABLE void submitGuess(const QString& guess);
  /// Подсказка «цифра на позиции»: одна на партию, только в Playing.
  /// Повтор — errorOccurred; вне партии — errorOccurred.
  Q_INVOKABLE void requestHint();
  Q_INVOKABLE void reset();

 signals:
  void phaseChanged();
  void lengthChanged();
  void allowRepeatChanged();
  void attemptLimitChanged();
  void historyChanged();
  void errorOccurred(const QString& message);
  void hintUsedChanged();
  /// Позиция 1-based (ядро отдаёт 0-based — конвертируем здесь, QML не думает).
  void hintReady(int position, int digit);

 private:
  Q_PROPERTY(Phase phase READ phase NOTIFY phaseChanged)
  Q_PROPERTY(Mode mode READ mode CONSTANT)
  Q_PROPERTY(int length READ length NOTIFY lengthChanged)
  Q_PROPERTY(bool allowRepeat READ allowRepeat NOTIFY allowRepeatChanged)
  Q_PROPERTY(int attemptLimit READ attemptLimit NOTIFY attemptLimitChanged)
  Q_PROPERTY(int attemptsUsed READ attemptsUsed NOTIFY historyChanged)
  Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
  Q_PROPERTY(QString secret READ secret NOTIFY phaseChanged)
  Q_PROPERTY(bool hintUsed READ hintUsed NOTIFY hintUsedChanged)
  Q_PROPERTY(int presetCount READ presetCount CONSTANT)

  bc::GameState game_;  // единственный источник истории попыток
  std::mt19937 rng_;
  enum Phase phase_ = Setup;
  int attemptLimit_ = 0;
  bool hintUsed_ = false;  // однократность подсказки — здесь, GameState не распушается
};
