#include "gamebridge.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include <QtCore/QVariantMap>

#include "core/hint.hpp"

GameBridge::GameBridge(QObject* parent)
    : QObject(parent), rng_(std::random_device{}()) {}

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

void GameBridge::requestHint() {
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
