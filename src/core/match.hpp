#pragma once

namespace bc 
{

  enum class Turn { Player1, Player2 };

  constexpr int turnIndex(Turn turn) noexcept 
  {
    return turn == Turn::Player1 ? 0 : 1;
  }

  constexpr Turn otherTurn(Turn turn) noexcept 
  {
    return turn == Turn::Player1 ? Turn::Player2 : Turn::Player1;
  }

  inline constexpr int kMatchRounds = 2;

  struct MatchState 
  {
    int round = 0;
    Turn maker = Turn::Player1;
    int wins[2] = {0, 0};
    int attempts[2] = {0, 0};
    bool guessed[2] = {false, false};
  };

  enum class RoundResult 
  {
    OpponentPending,
    FewerAttempts,
    OpponentMissed,
    Draw,
  };

  struct RoundOutcome 
  {
    int winner;
    RoundResult result;
  };

  RoundOutcome finishRound(MatchState& match, bool guessed, int attemptsTaken);

  bool matchFinished(const MatchState& match) noexcept;

}
