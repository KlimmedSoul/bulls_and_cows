// История партии. Хранит введённую последовательность и число быков с коровами.

#pragma once

#include <string>

#include "core/score.hpp"

namespace bc 
{

  struct Feedback 
  {
    std::string guess;
    Score score;
  };

}
