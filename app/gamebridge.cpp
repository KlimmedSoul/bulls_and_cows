#include "gamebridge.hpp"

#include <algorithm>
#include <stdexcept>

#include <QtCore/QVariantMap>

GameBridge::GameBridge(QObject* parent)
    : QObject(parent), rng_(std::random_device{}()) {}

int GameBridge::attemptsUsed() const noexcept {
  // int: значение потребляется QML (значения ≤ десятков), std::size_t здесь только внутри ядра.
  return static_cast<int>(history_.size());
}

QString GameBridge::secret() const {
  return phase_ == Won ? QString::fromStdString(game_.secret) : QString();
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

  game_ = bc::createGame(cfg, rng_);
  attemptLimit_ = limit;
  history_.clear();
  history_.reserve(limit > 0 ? static_cast<std::size_t>(limit) : 16);

  emit lengthChanged();
  emit allowRepeatChanged();
  emit attemptLimitChanged();
  emit historyChanged();
  phase_ = Playing;
  emit phaseChanged();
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

  bc::Score score;
  try {
    score = bc::attempt(game_, guess.toStdString());
  } catch (const std::invalid_argument& e) {
    emit errorOccurred(QString::fromUtf8(e.what()));
    return;
  }

  QVariantMap row;
  row[QStringLiteral("num")] = static_cast<int>(history_.size()) + 1;
  row[QStringLiteral("attempt")] = guess;
  row[QStringLiteral("bulls")] = score.bulls;
  row[QStringLiteral("cows")] = score.cows;
  history_.append(std::move(row));
  emit historyChanged();

  if (bc::isFinished(game_)) {
    phase_ = Won;
  } else if (attemptLimit_ > 0 &&
             bc::attemptCount(game_) >=
                 static_cast<std::size_t>(attemptLimit_)) {
    phase_ = Lost;
  }
  if (phase_ != Playing) {
    emit phaseChanged();
  }
}

void GameBridge::reset() {
  history_.clear();
  attemptLimit_ = 0;
  emit historyChanged();
  emit attemptLimitChanged();
  phase_ = Setup;
  emit phaseChanged();
}
