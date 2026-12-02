#pragma once

/// \file
/// Конфигурация партии и её валидация.

namespace bc {

/// \brief Параметры игры «Быки и коровы».
struct GameConfig {
  /// Длина загадываемой последовательности цифр, допускаются значения [2, 10].
  int length = 4;
  /// Разрешены ли повторяющиеся цифры в секрете.
  bool allowRepeat = false;
};

/// \brief Проверяет корректность конфигурации без выбрасывания исключения.
/// \param cfg Проверяемая конфигурация.
/// \return true, если конфигурация допустима.
bool isValidGameConfig(const GameConfig& cfg) noexcept;

/// \brief Валидирует конфигурацию.
/// \param cfg Проверяемая конфигурация.
/// \throws std::invalid_argument, если length вне допустимого диапазона.
void validateGameConfig(const GameConfig& cfg);

}  // namespace bc
