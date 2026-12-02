#pragma once

/// \file
/// Одна зафиксированная попытка: ввод игрока и его оценка.

#include <string>

#include "core/score.hpp"

namespace bc {

/// \brief Одна завершённая попытка: ввод игрока и его оценка.
struct Feedback {
  /// Строка попытки, как её ввёл игрок.
  std::string guess;
  /// Результат оценки этой попытки.
  Score score;
};

}  // namespace bc
