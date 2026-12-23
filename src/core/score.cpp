// Считает быков и коров для пары цифровых строк с учётом правил о повторяющихся цифрах.

#include "core/score.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace bc {
  
  // Проверяет настройки и обе строки, после чего возвращает вердикт. Неправильные данные вызывают invalid_argument.
  Score evaluate(const std::string& secret, const std::string& guess, const GameConfig& config) 
  {
    validateGameConfig(config);
  
    if (checkSequence(guess, config) != SequenceError::None) 
    {
      throw std::invalid_argument("Invalid guess");
    }
  
    if (checkSequence(secret, config) != SequenceError::None) 
    {
      throw std::invalid_argument("Invalid secret");
    }
  
    Score score;
    std::array<int, 10> secretDigits{};
    std::array<int, 10> guessDigits{};
  
    // Сначала считаем быков. Цифры с оставшихся позиций собираем по частотам.
    for (int i = 0; i < config.length; ++i) 
    {
      if (secret[i] == guess[i]) 
      {
        ++score.bulls;
      } else 
      {
        ++secretDigits[secret[i] - '0'];
        ++guessDigits[guess[i] - '0'];
      }
    }
  
    // У каждой цифры число коров ограничено меньшей из двух оставшихся частот.
    for (int digit = 0; digit < 10; ++digit) 
    {
      score.cows += std::min(secretDigits[digit], guessDigits[digit]);
    }
    return score;
  }
  
}
