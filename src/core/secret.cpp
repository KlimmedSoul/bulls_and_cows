#include "core/secret.hpp"

#include <algorithm>
#include <array>

namespace bc {

std::string generateSecret(const GameConfig& cfg, std::mt19937& rng) {
  validateGameConfig(cfg);

  std::string secret;
  secret.reserve(cfg.length);

  if (cfg.allowRepeat) {
    std::uniform_int_distribution<int> digitDist(0, 9);
    for (int i = 0; i < cfg.length; ++i) {
      secret.push_back(static_cast<char>('0' + digitDist(rng)));
    }
  } else {
    // Перемешать все 10 цифр и взять первые cfg.length — уникальность гарантирована.
    std::array<char, 10> digits = {'0', '1', '2', '3', '4',
                                   '5', '6', '7', '8', '9'};
    std::shuffle(digits.begin(), digits.end(), rng);
    secret.assign(digits.begin(), digits.begin() + cfg.length);
  }
  return secret;
}

bool isValidSecret(const GameConfig& cfg, const std::string& secret) noexcept {
  if (!isValidGameConfig(cfg) ||
      static_cast<int>(secret.size()) != cfg.length) {
    return false;
  }
  std::array<bool, 10> seen{};
  for (const char ch : secret) {
    if (ch < '0' || ch > '9') {
      return false;
    }
    const int d = ch - '0';
    if (!cfg.allowRepeat) {
      if (seen[d]) {
        return false;
      }
      seen[d] = true;
    }
  }
  return true;
}

}  // namespace bc
