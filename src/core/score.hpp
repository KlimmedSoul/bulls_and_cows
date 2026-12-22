// Объявляет результат проверки попытки и функцию подсчёта быков и коров.

#pragma once

#include <string>

#include "core/rules.hpp"

namespace bc 
{

  struct Score 
  {
    int bulls = 0;
    int cows = 0;
  };

  Score evaluate(const std::string& secret, const std::string& guess, const GameConfig& config);

}
