#pragma once

#include "core/rules.hpp"

namespace bc {

/// Пресет сложности: именованная тройка (длина, повторы, лимит попыток).
/// Значения — константы ядра, UI их не хардкодит.
struct Preset {
  const char* nameId;  // стабильный ключ имени для UI
  GameConfig config;
};

int presetCount() noexcept;

bool isValidPresetIdx(int idx) noexcept;

/// Пресет по индексу. Границы не проверяет — спереди isValidPresetIdx.
const Preset& presetByIdx(int idx);

/// Индекс точного совпадения или -1.
int presetForSettings(const GameConfig& config) noexcept;

}  // namespace bc
