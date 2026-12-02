#include "core/secret.hpp"

#include <algorithm>
#include <array>

namespace bc {

std::string generateSecret(const GameConfig& cfg, std::mt19937& rng) {
  validateGameConfig(cfg);

  std::string secret;
  secret.reserve(cfg.length);

  if (cfg.allowRepeat) {
    // Каждая позиция выбирается независимо, цифры могут повторяться.
    std::uniform_int_distribution<int> digitDist(0, 9);
    for (int i = 0; i < cfg.length; ++i) {
      secret.push_back(static_cast<char>('0' + digitDist(rng)));
    }
  } else {
    // Перемешиваем все десять цифр и берём первые cfg.length — так все
    // цифры гарантированно уникальны.
    std::array<char, 10> digits = {'0', '1', '2', '3', '4',
                                   '5', '6', '7', '8', '9'};
    std::shuffle(digits.begin(), digits.end(), rng);
    secret.assign(digits.begin(), digits.begin() + cfg.length);
  }
  return secret;
}

}  // namespace bc
