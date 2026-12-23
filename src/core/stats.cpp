// Вычисляет сводку и рекорды по загруженной истории партий.

#include "core/stats.hpp"

#include <algorithm>
#include <cstdint>

namespace bc 
{

  namespace {

    // Пустой фильтр принимает любые записи, непустой принимает только выбранный режим.
    bool matches(const GameRecord& r, const std::string& modeFilter) 
    {
      return modeFilter.empty() || r.mode == modeFilter;
    }

  }

  // Считает партии и победы, целый процент побед и среднее количество попыток, включая поражения.
  StatsSummary statsSummary(const Stats& stats, const std::string& modeFilter) 
  {
    StatsSummary s;
    std::int64_t attemptsSum = 0;
    for (const GameRecord& r : stats.records) 
    {
      if (!matches(r, modeFilter)) continue;
      ++s.played;

      if (r.won) ++s.won;
      attemptsSum += r.attempts;
    }
    if (s.played > 0) 
    {
      s.winrate = static_cast<int>(100LL * s.won / s.played);
      s.avgAttempts = static_cast<double>(attemptsSum) / static_cast<double>(s.played);
    }
    return s;
  }

  /*
    Для каждой комбинации настроек выбираем победу с наименьшим числом попыток.
    Группирует победы по ключу настроек, сохраняет минимум попыток и сортирует по ключу.
  */
  std::vector<BestRecord> bestRecords(const Stats& stats, const std::string& modeFilter) 
  {
    std::vector<BestRecord> best;
    for (const GameRecord& r : stats.records) 
    {
      if (!matches(r, modeFilter) || !r.won) continue;

      bool found = false;
      for (BestRecord& b : best) 
      {
        if (b.settings != r.settings) continue;

        found = true;
        if (r.attempts < b.attempts) 
        {
          b.attempts = r.attempts;
          b.isoDate = r.isoDate;
        }

        break;
      }

      if (!found) best.push_back(BestRecord{r.settings, r.attempts, r.isoDate});
    }
    std::sort(best.begin(), best.end(), [](const BestRecord& a, const BestRecord& b) { return a.settings < b.settings; });

    return best;
  }

}
