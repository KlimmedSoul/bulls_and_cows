// Структуры прогресса. Описывает результаты одиночных партий, ачивки, счётчики и сводку.

#pragma once

#include <map>
#include <string>
#include <vector>

#include "core/achievements.hpp"

namespace bc 
{

  // Постоянная запись о завершённой партии. settings служит ключом для группировки рекордов.
  struct GameRecord 
  {
    std::string mode;
    std::string presetId;
    std::string settings;
    bool won = false;
    int attempts = 0;
    std::string isoDate;
  };

  // Сохраняемый прогресс. Для ачивок ключом служит ID, а значением - дата открытия.
  struct Stats 
  {
    std::vector<GameRecord> records;
    std::map<std::string, std::string> achievements;
    PlayerCounters counters;
  };

  // Агрегаты для вкладки статистики. При пустой истории все показатели равны нулю.
  struct StatsSummary 
  {
    int played = 0;
    int won = 0;
    int winrate = 0;
    double avgAttempts = 0.0;
  };

  // Ключ настроек, число попыток лучшей победы и дата этой записи.
  struct BestRecord 
  {
    std::string settings;
    int attempts = 0;
    std::string isoDate;
  };

  // Считает партии и победы, целый процент побед и среднее количество попыток, включая поражения.
  StatsSummary statsSummary(const Stats& stats, const std::string& modeFilter);

  // Группирует победы по ключу настроек, сохраняет минимум попыток и сортирует по ключу.
  std::vector<BestRecord> bestRecords(const Stats& stats, const std::string& modeFilter);

}
