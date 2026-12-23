// Подсказка одиночного режима. Содержит позицию, считая с нуля, и цифру загаданного числа на этой позиции.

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

  // Выбирает одну не открытую цифру из диапазона от 0 до длины минус один и возвращает её значение.
  Hint makeHint(const GameState& game, std::mt19937& rng);

}
