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
  
  int presetCount() noexcept;
  
  bool isValidPresetIdx(int idx) noexcept;
  
  const Preset& presetByIdx(int idx);
  
  int presetForSettings(const GameConfig& config) noexcept;
  
}
