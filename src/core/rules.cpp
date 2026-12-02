#include "core/rules.hpp"

#include <stdexcept>
#include <string>

namespace bc {

namespace {
/// Минимально и максимально допустимая длина последовательности.
constexpr int kMinLength = 2;
constexpr int kMaxLength = 10;
}  // namespace

bool isValidGameConfig(const GameConfig& cfg) noexcept {
  return cfg.length >= kMinLength && cfg.length <= kMaxLength;
}

void validateGameConfig(const GameConfig& cfg) {
  if (!isValidGameConfig(cfg)) {
    throw std::invalid_argument(
        "GameConfig::length must be in range [" +
        std::to_string(kMinLength) + ", " + std::to_string(kMaxLength) +
        "]");
  }
}

}  // namespace bc
