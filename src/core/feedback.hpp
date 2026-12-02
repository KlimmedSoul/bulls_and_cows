#pragma once

#include <string>

#include "core/score.hpp"

namespace bc {

/// Одна завершённая попытка: ввод игрока и его оценка.
struct Feedback {
  std::string guess;
  Score score;
};

}  // namespace bc
