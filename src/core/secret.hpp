#pragma once

#include <random>
#include <string>

#include "core/rules.hpp"

namespace bc {

/// Случайный секрет по конфигурации: без повторов при allowRepeat == false.
/// Ведущий ноль разрешён — это цифровая последовательность, а не число.
/// \throws std::invalid_argument при некорректной cfg.
std::string generateSecret(const GameConfig& cfg, std::mt19937& rng);

/// Можно ли secret взять секретом cfg: длина == length, только цифры,
/// без повторов при allowRepeat == false. Проверка без исключения.
bool isValidSecret(const GameConfig& cfg, const std::string& secret) noexcept;

}  // namespace bc
