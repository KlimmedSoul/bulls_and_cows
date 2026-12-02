#include "core/feedback.hpp"

#include <stdexcept>
#include <utility>

#include "core/secret.hpp"

namespace bc {

Game::Game(const GameConfig& cfg, std::mt19937& rng)
    : config_(cfg), secret_(generateSecret(cfg, rng)) {}

Score Game::attempt(const std::string& guess) {
  if (finished()) {
    throw std::logic_error("Game: attempt after the game is finished");
  }
  // evaluate бросает std::invalid_argument при некорректном guess —
  // история при этом не меняется.
  Score score = evaluate(secret_, guess, config_);
  attempts_.push_back(Feedback{guess, score});
  return score;
}

bool Game::finished() const noexcept {
  if (attempts_.empty()) {
    return false;
  }
  const Score& last = attempts_.back().score;
  return last.bulls == config_.length;
}

}  // namespace bc
