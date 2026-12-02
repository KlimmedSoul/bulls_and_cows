#include "core/rules.hpp"

#include <stdexcept>

namespace bc {

namespace {
/// Минимально и максимально допустимая длина последовательности.
constexpr int kMinLength = 2;
constexpr int kMaxLength = 10;
}  // namespace

bool isValid(const GameConfig& cfg) noexcept {
  return cfg.length >= kMinLength && cfg.length <= kMaxLength;
}

void validate(const GameConfig& cfg) {
  if (!isValid(cfg)) {
    throw std::invalid_argument(
        "GameConfig::length must be in range [2, 10]");
  }
}

}  // namespace bc
