// Выбирает одну случайную позицию в секрете. Мост следит, чтобы подсказку брали один раз за партию.

#include "core/hint.hpp"

#include <cstddef>

namespace bc 
{

  // Выбирает равномерно одну позицию из диапазона от 0 до длины минус один и возвращает её цифру.
  Hint makeHint(const GameState& game, std::mt19937& rng) 
  {
    std::uniform_int_distribution<int> pos(0, game.config.length - 1);
    const int index = pos(rng);
    const int digit = game.secret[static_cast<std::size_t>(index)] - '0';
    return Hint{index, digit};
  }

}
