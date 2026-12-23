// Объявляет генерацию случайного секрета для одиночного режима.

#pragma once

#include <random>
#include <string>

#include "core/rules.hpp"

namespace bc {

  // Проверяет настройки и генерирует ровно length символов, сохраняя ведущие нули.
  // С повторами выбирает каждую цифру отдельно, без повторов перемешивает десять цифр и берёт префикс.
  std::string generateSecret(const GameConfig& config, std::mt19937& rng);

}
