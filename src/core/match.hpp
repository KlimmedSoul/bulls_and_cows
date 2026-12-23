// Данные матча на одном устройстве. Хранит роли и результаты двух раундов.

#pragma once

namespace bc 
{

  enum class Turn { Player1, Player2 };

  // Отображает Player1 и Player2 в индексы 0 и 1 для массивов результата.
  constexpr int turnIndex(Turn turn) noexcept 
  {
    return turn == Turn::Player1 ? 0 : 1;
  }

  // Возвращает противоположную роль игрока в матче.
  constexpr Turn otherTurn(Turn turn) noexcept 
  {
    return turn == Turn::Player1 ? Turn::Player2 : Turn::Player1;
  }

  inline constexpr int kMatchRounds = 2;

  // Массивы индексируются номером игрока. Счёт раундов отражает результат каждой смены ролей.
  struct MatchState 
  {
    int round = 0;
    Turn maker = Turn::Player1;
    int roundWins[2] = {0, 0};
    int attempts[2] = {0, 0};
    bool guessed[2] = {false, false};
  };

  // Причина результата используется мостом для выбора текста. OpponentPending означает, что второй раунд ещё впереди.
  enum class RoundResult 
  {
    OpponentPending,
    FewerAttempts,
    OpponentMissed,
    Draw,
  };

  // winner — индекс победителя раунда при OpponentPending, иначе победителя матча или -1 при ничьей.
  struct RoundOutcome 
  {
    int winner;
    RoundResult result;
  };

  // Фиксирует количество попыток и успех текущего отгадывающего, меняет загадывающего и возвращает итог.
  // В завершённом матче выбрасывает std::logic_error.
  RoundOutcome finishRound(MatchState& match, bool guessed, int attemptsTaken);

  // Проверяет достижение фиксированного числа завершённых раундов.
  bool matchFinished(const MatchState& match) noexcept;

}
