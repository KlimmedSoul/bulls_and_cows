// Хранит сложности «Новичек», «Классика» и «Мастер». Находит пресет по точному совпадению настроек.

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

  // Количество настроек в статическом каталоге.
  int presetCount() noexcept 
  {
    return static_cast<int>(sizeof(kPresets) / sizeof(Preset));
  }

  // Проверяет нижнюю и верхнюю границы перед чтением пресета.
  bool isValidPresetIdx(int idx) noexcept 
  {
    return idx >= 0 && idx < presetCount();
  }

  // Возвращает пресет по проверенному индексу.
  const Preset& presetByIdx(int idx) { return kPresets[idx]; }

  // Требует совпадения длины, повторов и лимита. Возвращает -1, если совпадений нет.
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
