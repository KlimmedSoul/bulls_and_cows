// Хранит параметры «Новичка», «Классики» и «Мастера». Находит пресет по точному совпадению настроек.

#include "core/presets.hpp"

namespace bc 
{
  namespace 
  {
    constexpr Preset kPresets[] = 
    {
        {"novice", {3, false, 15}},
        {"classic", {4, false, 10}},
        {"master", {6, true, 12}},
    };
  }

  int presetCount() noexcept 
  {
    return static_cast<int>(sizeof(kPresets) / sizeof(Preset));
  }

  bool isValidPresetIdx(int idx) noexcept 
  {
    return idx >= 0 && idx < presetCount();
  }

  const Preset& presetByIdx(int idx) { return kPresets[idx]; }

  int presetForSettings(const GameConfig& config) noexcept 
  {
    for (int i = 0; i < presetCount(); ++i) 
    {
      const GameConfig& preset = kPresets[i].config;
      if (preset.length == config.length && preset.allowRepeat == config.allowRepeat && preset.attemptLimit == config.attemptLimit) 
      {
        return i;
      }
    }
    return -1;
  }
}
