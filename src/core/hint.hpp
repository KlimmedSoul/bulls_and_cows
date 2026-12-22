#pragma once

#include <random>

#include "core/game.hpp"

namespace bc 
{

  struct Hint 
  {
    int index;
    int digit;
  };

  Hint makeHint(const GameState& game, std::mt19937& rng);

}
