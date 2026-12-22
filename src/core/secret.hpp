// Объявляет генерацию случайного секрета для одиночного режима.

#pragma once

#include <random>
#include <string>

#include "core/rules.hpp"

namespace bc {

  std::string generateSecret(const GameConfig& config, std::mt19937& rng);

}
