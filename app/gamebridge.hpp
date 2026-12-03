#pragma once

#include <random>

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

/// Адаптер bc:: ядра для QML: игровой логики здесь нет, только вызовы ядра.
/// secret() пуст, пока раунд/партия в игре, раскрыт в Won и Lost —
/// инвариант и для одиночной партии, и для хот-сит раунда.
class GameBridge : public QObject {
  Q_OBJECT
  QML_ELEMENT
 public:
  // MakerSecret/Veil — фазы хот-сита: ввод секрета с маской и передача устройства.
  enum Phase { Setup, Playing, Won, Lost, MakerSecret, Veil };
  Q_ENUM(Phase)
  enum Mode { Guessing, Hotseat };
  Q_ENUM(Mode)

  explicit GameBridge(QObject* parent = nullptr);

  enum Phase phase() const noexcept { return phase_; }
  enum Mode mode() const noexcept { return mode_; }
  int length() const noexcept { return game_.config.length; }
  bool allowRepeat() const noexcept { return game_.config.allowRepeat; }
  int attemptLimit() const noexcept { return attemptLimit_; }
  int attemptsUsed() const noexcept;
  QVariantList history() const;
  QString secret() const;
  int presetCount() const noexcept { return bc::presetCount(); }
  bool hintUsed() const noexcept { return hintUsed_; }
  /// Хот-сит: номер текущего раунда (1-based).
  int hotseatRound() const noexcept { return match_.round + 1; }
  /// Хот-сит: 0/1 — кто загадывает текущий раунд.
  int hotseatMaker() const noexcept { return bc::turnIndex(match_.maker); }
  /// Хот-сит: счёт побед [игрок1, игрок2].
  QVariantList hotseatScore() const;
  /// Хот-сит: матч (оба раунда) сыгран.
  bool matchOver() const noexcept { return bc::matchFinished(match_); }
  /// Хот-сит: текст итога завершённого раунда/матча для оверлея.
  QString roundResultText() const { return roundText_; }
  /// Сохранение битое/подделанное: цифры в UI не показываем, лечит только clearStats.
  bool tampered() const noexcept { return tampered_; }
  QVariantMap statsSummary() const;
  /// История сыгранных партий, newest first, не больше 50.
  QVariantList historyList() const;
  /// Лучшая победа на набор настроек (для таба «Рекорды»).
  QVariantList recordsList() const;
  /// Тайбы таба «Награды» в порядке таблицы достижений: id, title, desc,
  /// date ("" — не выдано).
  QVariantList achievementsList() const;

  /// Настройки приложения (блок "settings" сейва). Мост их хранит и персистит,
  /// к окну/AudioKit применяет Main.qml по сигналам — мост окно не видит.
  int volume() const noexcept { return settings_.volume; }
  QString resolution() const { return QString::fromStdString(settings_.resolution); }
  bool fullscreen() const noexcept { return settings_.fullscreen; }

  Q_INVOKABLE void startGame(int len, bool repeat, int limit);
  /// Хот-сит: старт матча из Setup (cfg одинакова для обоих раундов).
  /// Фиксировано bc::kMatchRounds раунда, роли меняются; фаза MakerSecret.
  Q_INVOKABLE void startMatch(int len, bool repeat, int limit);
  /// Хот-сит, фаза MakerSecret: секрет загадывающего игрока под cfg.
  /// Валидация как у попытки; далее фаза Veil (передача устройства).
  Q_INVOKABLE void submitSecret(const QString& secret);
  /// Хот-сит, фаза Veil: второй игрок взял устройство, начинается отгадывание.
  Q_INVOKABLE void beginGuessing();
  /// Хот-сит, фаза Playing: попытка + ВЕРДИКТ РУКОЙ (судит второй игрок):
  /// быки/коровы задаёт загадавший, приложение их не пересчитывает.
  /// bulls == длина — раунд выигран отгадывающим; лимит попыток — проигрыш.
  Q_INVOKABLE void submitVerdict(const QString& guess, int bulls, int cows);
  /// Хот-сит: следующий раунд после конца раунда (roles меняются).
  Q_INVOKABLE void nextRound();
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
  /// Пустой подписанный файл, tampered=false — единственное «лекарство» пасхалки.
  /// Чистит и настройки (дефолты, сигналы volume/resolution/fullscreen).
  Q_INVOKABLE void clearStats();

  /// Настройки: валидация, запись в сейв сразу при изменении, сигнал применяющему.
  Q_INVOKABLE void setVolume(int volume);
  /// "WxH" только из списка пресетов — свободный ввод не принимается.
  Q_INVOKABLE void setResolution(const QString& resolution);
  Q_INVOKABLE void setFullscreen(bool on);
  /// Смена громкости — перегенерация scaled-копий wav во temp (дебаунс держит
  /// QML-таймер на драг слайдера). Каталог для AudioKit.soundsDir, "" — тишина.
  Q_INVOKABLE QString rescaleSounds() const;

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
  void tamperedChanged();
  void statsChanged();
  void modeChanged();
  /// Хот-сит: данные матча (раунд, роли, счёт) изменились.
  void hotseatChanged();
  /// Хот-сит: раунд завершён. winner — 0/1: лидер (отгадывающий, угадавший
  /// промежуточного раунда) или победитель матча; -1 — промах в первом
  /// раунде/ничья. text — готовая строка для оверлея (счёт и причина).
  void roundEnded(int winner, const QString& text);
  /// Выдано новое достижение (once — фильтр по хранилищу внутри моста).
  void achievementUnlocked(const QString& id, const QString& title);
  /// Кэш фактов выдачи изменился (тайбы таба «Награды»).
  void achievementsChanged();
  /// Эмоция пастуха, int == bc::Emotion (enum экземпляром не отдаём — review #4);
  /// только соло-режим: в хот-сите загадывает человек, персонажа нет.
  void pastuhEmotion(int emotion);
  /// Настройки изменились (применяющему — Main.qml: размер/fullscreen окна,
  /// перегенерация звуков).
  void volumeChanged();
  void resolutionChanged();
  void fullscreenChanged();

 private:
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

  static constexpr qsizetype kHistoryCap = 50;  // потолок списка в UI

  /// Финал партии: запись в кэш и на диск. В tampered состоянии файл не трогаем.
  void recordFinishedGame(bool won);
  /// Проверка строки цифр под текущую cfg: длина/только цифры/повторы.
  /// Пустая строка — ввод корректен (общая валидация попытки и секрета).
  QString sequenceError(const QString& seq) const;
  /// Хот-сит: завершение раунда — finishRound в ядре, текст и сигналы.
  void finishHotseatRound(bool guessed);
  /// Выдать ещё не выданные id из ответа ядра onEvent: запись в кэш
  /// stats_ (на диск уходит с ближайшим финалом партии) и сигналы.
  void grantAchievements(const std::vector<bc::AchievementId>& ids);
  /// Событие AttemptScored: обновить счётчики и позвать onEvent.
  void reportAttempt(bc::EventMode mode);
  /// Событие GameWon (финал выигранной партии/раунда): onEvent без записи на диск.
  void reportGameWon();
  /// Биты цифр, ставших быками на последней попытке (секрет + последний ход).
  unsigned lastAttemptBullDigits() const;
  /// Перезапись сейва после изменения настроек; в tampered — файл не трогаем
  /// (настройки тогда не пишутся, как и статистика).
  void persistSettings();

  bc::GameState game_;  // единственный источник истории попыток
  bc::MatchState match_;  // данные матча — POD, живёт в мосте
  std::mt19937 rng_;
  enum Phase phase_ = Setup;
  enum Mode mode_ = Guessing;
  QString roundText_;  // итог раунда/матча для оверлея
  int attemptLimit_ = 0;
  bool hintUsed_ = false;  // однократность подсказки — здесь, GameState не распушается
  bc::Stats stats_;  // кэш хранилища: чтение раз на запуск, запись на финал;
                     // счётчики ачивок (stats_.counters) живут и сидируются здесь
  store::Settings settings_;  // кэш блока "settings": пишем сразу при изменении
  bool tampered_ = false;
};
