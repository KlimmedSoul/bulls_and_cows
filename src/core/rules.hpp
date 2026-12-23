// Общие настройки и проверка цифровых последовательностей для числа и попыток.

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

  // Возвращает true для длины 2-10 и неотрицательного лимита.
  bool isValidGameConfig(const GameConfig& config) noexcept;
  // Прерывает внутреннюю операцию исключением invalid_argument при неверных настройках.
  void validateGameConfig(const GameConfig& config);

  // Возвращает первую причину отказа в порядке: 1) длина 2) допустимые цифры 3) повторы.
  SequenceError checkSequence(const std::string& sequence, const GameConfig& config) noexcept;

}
