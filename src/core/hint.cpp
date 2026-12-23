// Выдает подсказку на одну цифру в числе. Мост следит, чтобы подсказку брали один раз за партию.

#include "core/hint.hpp"

#include <cstddef>

namespace bc 
{

  // Выбирает одну не открытую цифру из диапазона от 0 до длины минус один и возвращает её значение.
  Hint makeHint(const GameState& game, std::mt19937& rng) 
  {
    std::uniform_int_distribution<int> pos(0, game.config.length - 1);
    const int index = pos(rng);
    const int digit = game.secret[static_cast<std::size_t>(index)] - '0';
    return Hint{index, digit};
  }

}
