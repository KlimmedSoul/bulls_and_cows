#include "core/match.hpp"

namespace bc {

MatchState startMatch(const RoundConfig& config) {
  MatchState match;
  match.config = config;
  return match;  // round == 0, первым загадывает Player1
}

RoundOutcome finishRound(MatchState& match, bool guessed, int attemptsTaken) {
  const int guesser = turnIndex(otherTurn(match.maker));
  match.guessed[guesser] = guessed;
  match.attempts[guesser] = attemptsTaken;
  ++match.round;
  match.maker = otherTurn(match.maker);

  RoundOutcome out;
  if (!matchFinished(match)) {
    // Соперник ещё не отыграл: лидирует угадавший, при промахе лидера нет.
    out.result = RoundResult::OpponentPending;
    out.winner = guessed ? guesser : -1;
    return out;
  }
  if (match.guessed[0] && match.guessed[1] &&
      match.attempts[0] != match.attempts[1]) {
    out.result = RoundResult::FewerAttempts;
    out.winner = match.attempts[0] < match.attempts[1] ? 0 : 1;
  } else if (match.guessed[0] != match.guessed[1]) {
    out.result = RoundResult::OpponentMissed;
    out.winner = match.guessed[0] ? 0 : 1;
  } else {
    out.result = RoundResult::Draw;  // оба промахнулись или поровну попыток
    out.winner = -1;
  }
  if (out.winner >= 0) {
    ++match.wins[out.winner];
  }
  return out;
}

bool matchFinished(const MatchState& match) noexcept {
  return match.round >= kMatchRounds;
}

}  // namespace bc
