#pragma once

/// \file
/// Генерация загаданной последовательности по конфигурации.

#include <random>
#include <string>

#include "core/rules.hpp"

namespace bc {

/// \brief Генерирует случайный секрет согласно конфигурации.
///
/// При cfg.allowRepeat == false все цифры уникальны; иначе каждая позиция
/// выбирается независимо. Ведущий ноль разрешён: секрет — цифровая
/// последовательность, а не число.
///
/// \param cfg Конфигурация партии.
/// \param rng Источник случайности (обычно std::mt19937, живущий на уровне
///            партии/приложения, чтобы не создавать свой на каждый вызов).
/// \throws std::invalid_argument, если cfg некорректна.
/// \return Строка длины cfg.length, состоящая только из цифр.
std::string generateSecret(const GameConfig& cfg, std::mt19937& rng);

}  // namespace bc
