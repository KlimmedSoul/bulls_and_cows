// Структуры прогресса. Описывает результаты одиночных партий, награды, счётчики и сводку.

#pragma once

#include <map>
#include <string>
#include <vector>

#include "core/achievements.hpp"

namespace bc 
{

  struct GameRecord 
  {
    std::string mode;
    std::string presetId;
    std::string settings;
    bool won = false;
    int attempts = 0;
    std::string isoDate;
  };

  struct Stats 
  {
    std::vector<GameRecord> records;
    std::map<std::string, std::string> achievements;
    PlayerCounters counters;
  };

  struct StatsSummary 
  {
    int played = 0;
    int won = 0;
    int winrate = 0;
    double avgAttempts = 0.0;
  };

  struct BestRecord 
  {
    std::string settings;
    int attempts = 0;
    std::string isoDate;
  };

  StatsSummary statsSummary(const Stats& stats, const std::string& modeFilter);

  std::vector<BestRecord> bestRecords(const Stats& stats, const std::string& modeFilter);

}
