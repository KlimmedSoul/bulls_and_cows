// Интерфейс сохранений. Описывает настройки окна и звука, результат загрузки и операции с файлом.

#pragma once

#include <string>

#include "core/stats.hpp"

namespace store {

  // Значения по умолчанию для нового профиля.
  struct Settings 
  {
    int volume = 100;
    std::string resolution = "1280x720";
    bool fullscreen = false;
  };

  // При неверном файле флаг tampered сообщает мосту, что нужен явный сброс.
  struct LoadResult 
  {
    bc::Stats stats;
    Settings settings;
    bool tampered = false;
  };

  std::string statsFilePath();

  LoadResult loadStats();

  bool saveStats(const bc::Stats& stats, const Settings& settings);

}
