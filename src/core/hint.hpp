#pragma once

#include <random>

#include "core/game.hpp"

namespace bc {

struct Hint {
  int index;  // Позиция с нуля.
  int digit;
};

Hint makeHint(const GameState& game, std::mt19937& rng);

}  // namespace bc
