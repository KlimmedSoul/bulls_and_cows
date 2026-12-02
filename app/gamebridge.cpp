#include "gamebridge.hpp"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include <QtCore/QDateTime>
#include <QtCore/QVariantMap>

#include "core/hint.hpp"
#include "statsstore.hpp"

GameBridge::GameBridge(QObject* parent)
    : QObject(parent), rng_(std::random_device{}()) {
  // Чтение хранилища — ровно один раз на запуск (дальше только запись на финал).
  const store::LoadResult saved = store::loadStats();
  stats_ = std::move(saved.stats);
  tampered_ = saved.tampered;
}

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
    recordFinishedGame(phase_ == Won);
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

// ---------------- статистика ----------------

QVariantMap GameBridge::statsSummary() const {
  const bc::StatsSummary s = bc::statsSummary(stats_, "guess");
  QVariantMap out;
  out[QStringLiteral("played")] = s.played;
  out[QStringLiteral("won")] = s.won;
  out[QStringLiteral("winrate")] = s.winrate;
  out[QStringLiteral("avgAttempts")] = s.avgAttempts;
  return out;
}

QVariantList GameBridge::historyList() const {
  QVariantList out;
  for (auto it = stats_.records.rbegin();
       it != stats_.records.rend() && out.size() < kHistoryCap; ++it) {
    QVariantMap row;
    row[QStringLiteral("won")] = it->won;
    row[QStringLiteral("attempts")] = it->attempts;
    row[QStringLiteral("settings")] = QString::fromStdString(it->settings);
    row[QStringLiteral("isoDate")] = QString::fromStdString(it->isoDate);
    out.append(std::move(row));
  }
  return out;
}

QVariantList GameBridge::recordsList() const {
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

void GameBridge::clearStats() {
  stats_ = bc::Stats{};
  store::saveStats(stats_);  // чистый подписанный файл
  if (tampered_) {
    tampered_ = false;
    emit tamperedChanged();
  }
  emit statsChanged();
}

void GameBridge::recordFinishedGame(bool won) {
  // В tampered состоянии файл не трогаем: подделка лечится только clearStats,
  // иначе пасхалка чинила бы сама себя уже на следующем запуске.
  if (tampered_)
    return;
  bc::GameRecord rec;
  rec.mode = "guess";
  const int preset = bc::presetForSettings(game_.config, attemptLimit_);
  if (preset >= 0)
    rec.presetId = bc::presetByIdx(preset).nameId;
  rec.settings = std::to_string(game_.config.length);
  if (game_.config.allowRepeat)
    rec.settings += 'r';
  rec.settings += '/' + std::to_string(attemptLimit_);
  rec.won = won;
  rec.attempts = static_cast<int>(game_.history.size());
  rec.isoDate = QDateTime::currentDateTime()
                    .toString(QStringLiteral("yyyy-MM-ddTHH:mm"))
                    .toStdString();
  stats_.records.push_back(std::move(rec));
  store::saveStats(stats_);  // запись только на финал партии, не на ход
  emit statsChanged();
}
