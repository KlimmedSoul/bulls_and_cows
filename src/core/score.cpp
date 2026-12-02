#include "core/score.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <stdexcept>

namespace bc {

namespace {

/// Проверяет, что строка — это цифровая последовательность заданной длины,
/// и бросает std::invalid_argument с понятным сообщением иначе.
void checkDigitString(const std::string& value, int expectedLength,
                      const char* name) {
  if (static_cast<int>(value.size()) != expectedLength) {
    throw std::invalid_argument(std::string(name) +
                                ": wrong length, expected " +
                                std::to_string(expectedLength));
  }
  for (char ch : value) {
    if (std::isdigit(static_cast<unsigned char>(ch)) == 0) {
      throw std::invalid_argument(std::string(name) +
                                  ": must contain digits only");
    }
  }
}

}  // namespace

Score evaluate(const std::string& secret, const std::string& guess,
               const GameConfig& cfg) {
  validateGameConfig(cfg);
  checkDigitString(guess, cfg.length, "guess");
  checkDigitString(secret, cfg.length, "secret");

  Score score;
  // Вхождения цифр на не-быковых позициях: отдельно для секрета и попытки.
  std::array<int, 10> secretDigits{};
  std::array<int, 10> guessDigits{};

  for (int i = 0; i < cfg.length; ++i) {
    if (secret[i] == guess[i]) {
      ++score.bulls;
    } else {
      ++secretDigits[secret[i] - '0'];
      ++guessDigits[guess[i] - '0'];
    }
  }

  // Корова — цифра есть с обеих сторон, но не на своём месте; при повторах
  // вклад цифры равен минимуму её остаточных вхождений.
  for (int digit = 0; digit < 10; ++digit) {
    score.cows += std::min(secretDigits[digit], guessDigits[digit]);
  }
  return score;
}

}  // namespace bc
