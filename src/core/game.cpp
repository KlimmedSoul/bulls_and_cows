#include "core/game.hpp"

#include <stdexcept>
#include <string>

#include "core/secret.hpp"

namespace bc {

GameState createGame(const GameConfig& cfg, std::mt19937& rng) {
  GameState game;
  game.config = cfg;
  game.secret = generateSecret(cfg, rng);
  return game;
}

Score attempt(GameState& game, const std::string& guess) {
  if (isFinished(game)) {
    throw std::logic_error("bc::attempt: the game is already finished");
  }
  // evaluate бросает std::invalid_argument при некорректном guess —
  // история при этом не меняется.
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
