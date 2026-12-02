#pragma once

#include "core/rules.hpp"

namespace bc {

/// Пресет сложности: именованная тройка (длина, повторы, лимит попыток).
/// Значения — константы ядра, UI их не хардкодит.
struct Preset {
  const char* nameId;  // стабильный ключ имени для UI
  GameConfig config;
  int attemptLimit;
};

int presetCount() noexcept;

bool isValidPresetIdx(int idx) noexcept;

/// Пресет по индексу. Границы не проверяет — спереди isValidPresetIdx.
const Preset& presetByIdx(int idx);

/// Индекс точного совпадения (length, allowRepeat, attemptLimit) или -1.
/// attemptLimit < 0 — лимит не сравнивать (подсветка в режиме «я загадываю»,
/// где лимита попыток нет).
int presetForSettings(const GameConfig& cfg, int attemptLimit) noexcept;

}  // namespace bc
