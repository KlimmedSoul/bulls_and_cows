// Общие настройки и проверка цифровых последовательностей для секрета и попыток.

#pragma once

#include <string>

namespace bc {

  struct GameConfig
  {
    int length = 4;
    bool allowRepeat = false;
    // Нулевой лимит означает игру без ограничения попыток.
    int attemptLimit = 0;
  };

  enum class SequenceError { None, WrongLength, NonDigit, RepeatedDigit };

  bool isValidGameConfig(const GameConfig& config) noexcept;
  void validateGameConfig(const GameConfig& config);

  SequenceError checkSequence(const std::string& sequence, const GameConfig& config) noexcept;

}
