#include "core/score.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace bc {

Score evaluate(const std::string& secret, const std::string& guess,
               const GameConfig& config) {
  validateGameConfig(config);
  if (checkSequence(guess, config) != SequenceError::None) {
    throw std::invalid_argument("Invalid guess");
  }
  if (checkSequence(secret, config) != SequenceError::None) {
    throw std::invalid_argument("Invalid secret");
  }

  Score score;
  // Остаточные вхождения цифр на не-быковых позициях.
  std::array<int, 10> secretDigits{};
  std::array<int, 10> guessDigits{};

  for (int i = 0; i < config.length; ++i) {
    if (secret[i] == guess[i]) {
      ++score.bulls;
    } else {
      ++secretDigits[secret[i] - '0'];
      ++guessDigits[guess[i] - '0'];
    }
  }

  // Корова цифры = минимум её остаточных вхождений с обеих сторон.
  for (int digit = 0; digit < 10; ++digit) {
    score.cows += std::min(secretDigits[digit], guessDigits[digit]);
  }
  return score;
}

}  // namespace bc
