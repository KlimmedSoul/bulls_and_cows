// Описывает пресет сложности и функции поиска готовых настроек партии.

#pragma once

#include "core/rules.hpp"

namespace bc 
{
  
  struct Preset 
  {
    const char* nameId;
    GameConfig config;
  };
  
  // Количество настроек в статическом каталоге.
  int presetCount() noexcept;
  
  // Проверяет нижнюю и верхнюю границы перед чтением пресета.
  bool isValidPresetIdx(int idx) noexcept;
  
  // Возвращает пресет по проверенному индексу.
  const Preset& presetByIdx(int idx);
  
  // Требует совпадения длины, повторов и лимита. Возвращает -1, если совпадений нет.
  int presetForSettings(const GameConfig& config) noexcept;
  
}
