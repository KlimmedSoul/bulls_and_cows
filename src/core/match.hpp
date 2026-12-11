#pragma once

namespace bc {

/// Ход в хот-сите. Значение Turn используется как индекс массивов MatchState.
enum class Turn { Player1, Player2 };

constexpr int turnIndex(Turn turn) noexcept {
  return turn == Turn::Player1 ? 0 : 1;
}

constexpr Turn otherTurn(Turn turn) noexcept {
  return turn == Turn::Player1 ? Turn::Player2 : Turn::Player1;
}

/// Раундов в матче ровно два: по одному в каждой роли.
inline constexpr int kMatchRounds = 2;

/// Состояние матча «два игрока на одном устройстве». Простой агрегат;
/// инварианты поддерживает finishRound(), тип сам их не контролирует:
///  - каждый раунд завершается ровно одним вызовом finishRound();
///  - до завершения последнего раунда wins[] нулевые — счёт это сравнение
///    итоговых результатов, а не накопление по раундам;
///  - maker — кто загадывает ТЕКУЩИЙ раунд, отгадывает otherTurn(maker).
struct MatchState {
  int round = 0;                     // завершённых раундов
  Turn maker = Turn::Player1;        // кто загадывает в текущем раунде
  int wins[2] = {0, 0};              // победы игроков (индекс — turnIndex)
  int attempts[2] = {0, 0};          // попыток каждым в роли отгадывающего
  bool guessed[2] = {false, false};  // угадал ли секрет соперника
};

/// Почему раунд/матч завершился именно так.
enum class RoundResult {
  OpponentPending,   // соперник ещё не отыграл (промежуточный итог раунда)
  FewerAttempts,     // оба угадали — меньше попыток
  OpponentMissed,    // один угадал, второй не успел
  Draw,              // оба не угадали или поровну попыток
};

struct RoundOutcome {
  int winner;        // 0/1, -1 — победителя нет
  RoundResult result;
};

/// Завершает текущий раунд (отгадывал otherTurn(maker)): результат вносится,
/// раунд засчитан, роли поменяны. На последнем раунде дополнительно считается
/// счёт: оба угадали — побеждает меньшее число попыток, угадал только один —
/// он, иначе ничья.
RoundOutcome finishRound(MatchState& match, bool guessed, int attemptsTaken);

bool matchFinished(const MatchState& match) noexcept;

}  // namespace bc
