#pragma once

namespace bc {

/// Параметры игры «Быки и коровы».
struct GameConfig {
  /// Длина последовательности, допускаются значения [2, 10].
  int length = 4;
  bool allowRepeat = false;
};

/// Проверка без исключения; validate — с \throws std::invalid_argument.
bool isValidGameConfig(const GameConfig& cfg) noexcept;

void validateGameConfig(const GameConfig& cfg);

}  // namespace bc
