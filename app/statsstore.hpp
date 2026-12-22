#pragma once

#include <string>

#include "core/stats.hpp"

namespace store {

  struct Settings 
  {
    int volume = 100;
    std::string resolution = "1280x720";
    bool fullscreen = false;
  };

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
