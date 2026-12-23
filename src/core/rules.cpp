/*
  Проверяет длину, лимит попыток и допустимость введённых цифр.
  Возвращает причину ошибки, чтобы интерфейс мог показать сообщение игроку.
*/ 

#include "core/rules.hpp"

#include <array>
#include <cstddef>
#include <stdexcept>

namespace bc {

  // Возвращает true для длины 2-10 и неотрицательного лимита.
  bool isValidGameConfig(const GameConfig& config) noexcept 
  {
    return config.length >= 2 && config.length <= 10 && config.attemptLimit >= 0;
  }

  // Прерывает внутреннюю операцию исключением invalid_argument при неверных настройках.
  void validateGameConfig(const GameConfig& config) 
  {
    if (!isValidGameConfig(config)) 
    {
      throw std::invalid_argument("Invalid game configuration");
    }
  }

  // Возвращает первую причину отказа в порядке: 1) длина 2) допустимые цифры 3) повторы.
  SequenceError checkSequence(const std::string& sequence, const GameConfig& config) noexcept 
  {
    if (sequence.size() != static_cast<std::size_t>(config.length)) 
    {
      return SequenceError::WrongLength;
    }

    for (char digit : sequence) 
    {
      if (digit < '0' || digit > '9') 
      {
        return SequenceError::NonDigit;
      }
    }

    // Массив seen отмечает уже встреченные цифры по их числовому значению.
    if (!config.allowRepeat) 
    {
      std::array<bool, 10> seen{};
      for (char digit : sequence) 
      {
        const int index = digit - '0';
        if (seen[index]) 
        {
          return SequenceError::RepeatedDigit;
        }
        seen[index] = true;
      }
    }
    return SequenceError::None;
  }

}
