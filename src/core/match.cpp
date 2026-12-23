// Подводит итог раунда и меняет роли. После двух раундов определяет победителя по числу попыток.

#include "core/match.hpp"

#include <stdexcept>

namespace bc {

  // Фиксирует количество попыток и успех текущего отгадывающего, меняет загадывающего и возвращает итог.
  RoundOutcome finishRound(MatchState& match, bool guessed, int attemptsTaken) 
  {
    if (matchFinished(match))
    {
      throw std::logic_error("The match is already finished");
    }

    // Результат записываем для отгадывающего до передачи роли загадывающего.
    const int maker = turnIndex(match.maker);
    const int guesser = turnIndex(otherTurn(match.maker));
    const int roundWinner = guessed ? guesser : maker;

    match.guessed[guesser] = guessed;
    match.attempts[guesser] = attemptsTaken;

    ++match.roundWins[roundWinner];
    ++match.round;
    match.maker = otherTurn(match.maker);

    RoundOutcome out;
    if (!matchFinished(match)) 
    {
      out.result = RoundResult::OpponentPending;
      out.winner = roundWinner;
      return out;
    }
    
    // Две победы сравниваем по числу попыток. Равный результат даёт ничью.
    if (match.guessed[0] && match.guessed[1] && match.attempts[0] != match.attempts[1]) 
    {
      out.result = RoundResult::FewerAttempts;
      out.winner = match.attempts[0] < match.attempts[1] ? 0 : 1;
    } 
    else if (match.guessed[0] != match.guessed[1]) 
    {
      out.result = RoundResult::OpponentMissed;
      out.winner = match.guessed[0] ? 0 : 1;
    } 
    else 
    {
      out.result = RoundResult::Draw;
      out.winner = -1;
    }

    return out;
  }

  // Проверяет достижение фиксированного числа завершённых раундов.
  bool matchFinished(const MatchState& match) noexcept 
  {
    return match.round >= kMatchRounds;
  }

}
