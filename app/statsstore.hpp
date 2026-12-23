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

  // Возвращает путь из BC_STATS_PATH или из системного каталога данных приложения.
  std::string statsFilePath();

  // Читает прогресс, настройки и состояние проверки. При первом запуске возвращает значения по умолчанию.
  LoadResult loadStats();

  // Заменяет сохранение целиком. Возвращает false при ошибке создания каталога или записи.
  bool saveStats(const bc::Stats& stats, const Settings& settings);

}
