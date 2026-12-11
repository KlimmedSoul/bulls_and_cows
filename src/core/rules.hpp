#pragma once

#include <string>

namespace bc {

struct GameConfig {
  int length = 4;
  bool allowRepeat = false;
  int attemptLimit = 0;  // 0 — играть без лимита
};

enum class SequenceError { None, WrongLength, NonDigit, RepeatedDigit };

bool isValidGameConfig(const GameConfig& config) noexcept;
void validateGameConfig(const GameConfig& config);

SequenceError checkSequence(const std::string& sequence,
                            const GameConfig& config) noexcept;

}  // namespace bc
