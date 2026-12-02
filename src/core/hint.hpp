#pragma once

#include <random>

#include "core/game.hpp"

namespace bc {

/// Подсказка за партию: сообщение цифры на позиции (DigitAt). Kind — задел
/// под будущие виды подсказок; текущая стратегия — только DigitAt.
/// Индекс 0-based; строковый текст и однократность — на мосту.
struct Hint {
  enum Kind { DigitAt, DigitIn, DigitAbsent };
  Kind kind;
  int index;
  int digit;
};

/// Подсказка для секрета партии: случайная позиция, digit == secret[index].
Hint makeHint(const GameState& game, std::mt19937& rng);

}  // namespace bc
