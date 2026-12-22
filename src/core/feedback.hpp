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
