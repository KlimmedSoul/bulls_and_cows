// Жизненный цикл партии. Создаёт число, оценивает одиночную попытку и определяет итог по истории.

#include "core/game.hpp"

#include <cstddef>
#include <stdexcept>

#include "core/secret.hpp"

namespace bc 
{

  /*
    В одиночной игре число генерируется. В хот-сите передается число загадывающего.
    Проверяет настройки и создаёт пустую историю. Для непустого аргумента secret проверяет заданное число.
  */
  GameState createGame(const GameConfig& config, std::mt19937& rng, const std::string& secret) 
  {
    if (secret.empty()) 
    {
      return GameState{config, generateSecret(config, rng), {}};
    }
    validateGameConfig(config);

    if (checkSequence(secret, config) != SequenceError::None) 
    {
      throw std::invalid_argument("Invalid secret");
    }
    return GameState{config, secret, {}};
  }

  // Проверяет, что партия продолжается, рассчитывает быков|коров и добавляет успешную попытку.
  Score attempt(GameState& game, const std::string& guess) 
  {
    if (gameResult(game) != GameResult::InProgress) 
    {
      throw std::logic_error("The game is already finished");
    }

    const Score score = evaluate(game.secret, guess, game.config);
    game.history.push_back(Feedback{guess, score});
    return score;
  }

  /*
    Проверка победы идёт первой, чтобы последняя допустимая попытка могла выиграть.
    По последней записи определяет победу, затем проверяет расход лимита. Нулевой лимит = бесконечное кол-во попыток.
  */
  GameResult gameResult(const GameState& game) noexcept 
  {
    if (!game.history.empty() && game.history.back().score.bulls == game.config.length) 
    {
      return GameResult::Won;
    }

    const int limit = game.config.attemptLimit;
    if (limit > 0 && game.history.size() >= static_cast<std::size_t>(limit)) 
    {
      return GameResult::Lost;
    }
    return GameResult::InProgress;
  }

}
