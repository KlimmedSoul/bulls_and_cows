#pragma once

#include <random>
#include <string>

#include "core/rules.hpp"

namespace bc {

/// Случайный секрет по конфигурации: без повторов при allowRepeat == false.
/// Ведущий ноль разрешён — это цифровая последовательность, а не число.
/// \throws std::invalid_argument при некорректных настройках.
std::string generateSecret(const GameConfig& config, std::mt19937& rng);

}  // namespace bc
