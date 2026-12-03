#pragma once

#include <map>
#include <string>
#include <vector>

#include "core/achievements.hpp"

namespace bc {

/// Партия, доигранная до конца: plain-запись хранилища. Режим «solve» из
/// игры удалён, но поле сохранено в формате (старые записи).
struct GameRecord {
  std::string mode;      // "guess"
  std::string presetId;  // ключ пресета или "" (настройки вручную)
  std::string settings;  // "6r/12": длина, 'r' при повторах, лимит (0 — без лимита)
  bool won = false;
  int attempts = 0;
  std::string isoDate;   // "2026-12-02T14:33"
};

struct Stats {
  std::vector<GameRecord> records;
  std::map<std::string, std::string> achievements;  // id → дата выдачи "2026-12-03T14:33"
  PlayerCounters counters;  // накопительные счётчики ачивок: персистятся, сид моста
};

/// Сводка для таба «Статистика».
struct StatsSummary {
  int played = 0;
  int won = 0;
  int winrate = 0;           // процент побед 0..100
  double avgAttempts = 0.0;
};

/// Лучшая (минимум попыток) победа на набор настроек.
struct BestRecord {
  std::string settings;
  int attempts = 0;
  std::string isoDate;
};

/// Сводка по записям режима modeFilter (пустой modeFilter — все режимы).
StatsSummary statsSummary(const Stats& stats, const std::string& modeFilter);

/// Для каждого settings — минимальные попытки среди побед; отсортировано
/// по settings для детерминированного порядка в UI.
std::vector<BestRecord> bestRecords(const Stats& stats, const std::string& modeFilter);

}  // namespace bc
