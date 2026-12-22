// Данные матча на одном устройстве. Хранит роли и результаты двух раундов.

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

  // Индекс полей attempts и guessed соответствует игроку, который отгадывал.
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

  /*
    winner равен 
    1) индексу игрока 
    2) минус одному, если победитель пока не определён или ничья
  */ 
  struct RoundOutcome 
  {
    int winner;
    RoundResult result;
  };

  RoundOutcome finishRound(MatchState& match, bool guessed, int attemptsTaken);

  bool matchFinished(const MatchState& match) noexcept;

}
