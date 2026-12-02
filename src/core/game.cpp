#include "core/game.hpp"

#include <stdexcept>
#include <string>

#include "core/secret.hpp"

namespace bc {

GameState createGame(const GameConfig& cfg, std::mt19937& rng,
                     const std::string& secret) {
  GameState game;
  game.config = cfg;
  if (secret.empty()) {
    game.secret = generateSecret(cfg, rng);
    return game;
  }
  validateGameConfig(cfg);
  if (!isValidSecret(cfg, secret)) {
    throw std::invalid_argument(
        "bc::createGame: secret does not match the configuration");
  }
  game.secret = secret;
  return game;
}

Score attempt(GameState& game, const std::string& guess) {
  if (isFinished(game)) {
    throw std::logic_error("bc::attempt: the game is already finished");
  }
  // Исключение из evaluate до push_back — history не меняется.
  Score score = evaluate(game.secret, guess, game.config);
  game.history.push_back(Feedback{guess, score});
  return score;
}

bool isFinished(const GameState& game) noexcept {
  if (game.history.empty()) {
    return false;
  }
  const Score& last = game.history.back().score;
  return last.bulls == game.config.length;
}

std::size_t attemptCount(const GameState& game) noexcept {
  return game.history.size();
}

}  // namespace bc
