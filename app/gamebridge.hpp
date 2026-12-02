#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QTimer>
#include <QtCore/QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

#include "core/game.hpp"
#include "core/presets.hpp"

/// Адаптер bc:: ядра для QML: игровой логики здесь нет, только вызовы ядра.
/// Guessing: secret() пуст в Setup/Playing, раскрыт в Won и Lost.
/// Solving: секрет игрока хранится в game_ (в UI не показывается до конца
/// партии), вердикты ходам ИИ вычисляет приложение — цикл автоматический.
class GameBridge : public QObject {
  Q_OBJECT
  QML_ELEMENT
 public:
  enum Phase { Setup, Playing, Won, Lost };
  Q_ENUM(Phase)
  enum Mode { Guessing, Solving };
  Q_ENUM(Mode)
  enum Speed { Normal, Fast, Turbo };
  Q_ENUM(Speed)
  enum class AiLevel { Novice, Middle, Master };
  Q_ENUM(AiLevel)

  explicit GameBridge(QObject* parent = nullptr);

  enum Phase phase() const noexcept { return phase_; }
  enum Mode mode() const noexcept { return mode_; }
  int length() const noexcept { return game_.config.length; }
  bool allowRepeat() const noexcept { return game_.config.allowRepeat; }
  int attemptLimit() const noexcept { return attemptLimit_; }
  int aiAttemptLimit() const noexcept { return aiAttemptLimit_; }
  /// Solving-Lost по лимиту ходов ИИ (иначе Lost — противоречие вердиктов).
  bool aiLostByLimit() const noexcept { return aiLostByLimit_; }
  int attemptsUsed() const noexcept;
  QVariantList history() const;
  QString secret() const;
  AiLevel aiLevel() const noexcept { return aiLevel_; }
  int presetCount() const noexcept { return bc::presetCount(); }
  QString currentAiGuess() const { return currentAiGuess_; }
  bool aiThinking() const noexcept { return aiThinking_; }
  bool paused() const noexcept { return paused_; }
  enum Speed speed() const noexcept { return speed_; }
  int aiAttemptsUsed() const noexcept;
  bool hintUsed() const noexcept { return hintUsed_; }

  Q_INVOKABLE void startGame(int len, bool repeat, int limit);
  /// Применить пресет к настройкам (len/repeat/limit) БЕЗ старта партии:
  /// пресет — быстрый ввод, старт по-прежнему startGame/startSolving.
  Q_INVOKABLE void applyPreset(int idx);
  /// Индекс пресета, точно совпадающего с настройками, или -1 (подсветка).
  /// limit < 0 — лимит не сравнивать (Solving, где его нет).
  Q_INVOKABLE int presetForSettings(int len, bool repeat, int limit) const;
  Q_INVOKABLE void submitGuess(const QString& guess);
  /// ИИ отгадывает секрет игрока: level — AiLevel (Novice/Middle/Master).
  /// secret — загаданное число; пусто — сгенерировать (для автотестов).
  /// Невалидный secret — errorOccurred, режим не стартует.
  /// aiLimit — максимум ходов ИИ: 0 — без лимита (обратная совместимость
  /// автотестов), иначе не меньше 5; нарушение — errorOccurred, старт нет.
  Q_INVOKABLE void startSolving(int len, bool repeat, int level,
                                const QString& secret = QString(),
                                int aiLimit = 0);
  /// Один ход ИИ вне таймера (API автотестов; партия идёт сама).
  Q_INVOKABLE void aiMove();
  /// Вердикт на последний ход ИИ. Неверный или противоречащий истории —
  /// errorOccurred без мутации состояния. Solving-UI не вызывается
  /// (вердикты считает приложение), API сохранено для автотестов.
  Q_INVOKABLE void submitVerdict(int bulls, int cows);
  Q_INVOKABLE void setPaused(bool on);
  /// Подсказка «цифра на позиции»: одна на партию, только guessing и Playing.
  /// Повтор — errorOccurred; вне партии/режима — errorOccurred.
  Q_INVOKABLE void requestHint();
  Q_INVOKABLE void reset();
  void setSpeed(enum Speed s);

 signals:
  void phaseChanged();
  void modeChanged();
  void lengthChanged();
  void allowRepeatChanged();
  void attemptLimitChanged();
  void aiAttemptLimitChanged();
  void historyChanged();
  void errorOccurred(const QString& message);
  void aiLevelChanged();
  void currentAiGuessChanged();
  void aiThinkingChanged();
  void pausedChanged();
  void speedChanged();
  void newAiGuess(const QString& guess);
  void hintUsedChanged();
  /// Позиция 1-based (ядро отдаёт 0-based — конвертируем здесь, QML не думает).
  void hintReady(int position, int digit);
  /// Одна фраза ленты «Ход мыслей» (Solving): цепочка перед каждым ходом ИИ.
  void thoughtReady(const QString& text);

 private:
  Q_PROPERTY(Phase phase READ phase NOTIFY phaseChanged)
  Q_PROPERTY(Mode mode READ mode NOTIFY modeChanged)
  Q_PROPERTY(int length READ length NOTIFY lengthChanged)
  Q_PROPERTY(bool allowRepeat READ allowRepeat NOTIFY allowRepeatChanged)
  Q_PROPERTY(int attemptLimit READ attemptLimit NOTIFY attemptLimitChanged)
  Q_PROPERTY(int aiAttemptLimit READ aiAttemptLimit NOTIFY
             aiAttemptLimitChanged)
  Q_PROPERTY(bool aiLostByLimit READ aiLostByLimit NOTIFY phaseChanged)
  Q_PROPERTY(int attemptsUsed READ attemptsUsed NOTIFY historyChanged)
  Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
  Q_PROPERTY(QString secret READ secret NOTIFY phaseChanged)
  Q_PROPERTY(AiLevel aiLevel READ aiLevel NOTIFY aiLevelChanged)
  Q_PROPERTY(QString currentAiGuess READ currentAiGuess
             NOTIFY currentAiGuessChanged)
  Q_PROPERTY(bool aiThinking READ aiThinking NOTIFY aiThinkingChanged)
  Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
  Q_PROPERTY(Speed speed READ speed WRITE setSpeed NOTIFY speedChanged)
  Q_PROPERTY(int aiAttemptsUsed READ aiAttemptsUsed NOTIFY historyChanged)
  Q_PROPERTY(bool hintUsed READ hintUsed NOTIFY hintUsedChanged)
  Q_PROPERTY(int presetCount READ presetCount CONSTANT)

  int thinkDelayMs() const noexcept;
  void startThinking();
  void onThinkTimeout();
  /// Фраза из пула через rng_, без повтора дважды подряд (лента «Ход мыслей»).
  QString pickThought(const QStringList& pool);
  void emitFlavorThought();
  void emitFactualThought();
  /// Выбор хода по бланчер-политике уровня (промах — random-consistent, ∈ live).
  /// \throws std::invalid_argument — из bc::pickExpectedSplit.
  std::string chooseMove();
  /// Показать pick, сыграть его, вынести вердикт; планирует следующий тик.
  void playMove(const std::string& pick);

  bc::GameState game_;  // единственный источник истории попыток
  std::mt19937 rng_;
  enum Phase phase_ = Setup;
  enum Mode mode_ = Guessing;
  int attemptLimit_ = 0;
  int aiAttemptLimit_ = 0;    // Solving: 0 — без лимита
  bool aiLostByLimit_ = false;

  QTimer thinkTimer_;  // singleShot: пауза перед следующим ходом ИИ
  // Кандидатные множества Solving: candidates_ — полный легальный набор
  // (неизменен за партию), live_ — индексы согласованных с вердиктами.
  std::vector<std::string> candidates_;
  std::vector<std::uint32_t> live_;
  // Автоцикл хода: тики 0→1→2→3 (вкусовая → фактическая → вывод → показ
  // хода); вывод содержит pick, сыгранным показываемым тиком позже.
  int thinkStage_ = 0;
  std::string pendingPick_;
  std::size_t liveBeforeLast_ = 0;  // |live| до фильтра последнего вердикта
  QString lastThought_;             // против повтора фразы дважды подряд
  QString currentAiGuess_;
  bool aiThinking_ = false;
  bool paused_ = false;
  enum Speed speed_ = Normal;
  bool hintUsed_ = false;  // однократность подсказки — здесь, GameState не распушается
  AiLevel aiLevel_ = AiLevel::Middle;  // по умолчанию — «Средний»
};
