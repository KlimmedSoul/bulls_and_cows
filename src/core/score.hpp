#pragma once

#include <string>

#include "core/rules.hpp"

namespace bc {

/// Результат оценки одной попытки.
struct Score {
  int bulls = 0;  // цифры угаданы и на своих местах
  int cows = 0;   // цифры угаданы, но не на своих местах
};

/// Оценивает попытку относительно секрета. Коровы считаются по минимуму
/// остаточных вхождений каждой цифры — корректно при повторах.
/// \throws std::invalid_argument при некорректных cfg/secret/guess.
/// Исключения вместо optional: это нарушения контракта (UI валидирует ввод
/// до вызова), их перехватывают на границе UI.
Score evaluate(const std::string& secret, const std::string& guess,
               const GameConfig& cfg);

}  // namespace bc
