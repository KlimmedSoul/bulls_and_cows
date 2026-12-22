// Подсказка одиночного режима. Содержит позицию, считая с нуля, и цифру секрета на этой позиции.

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
