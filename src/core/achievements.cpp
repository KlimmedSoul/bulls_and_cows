/*
  Каталог видимых достижений и правила выдачи. 
  Обработчики событий возвращают идентификаторы подходящих наград. Даты и повторную выдачу проверяет мост.
*/

#include "core/achievements.hpp"

#include <string_view>

namespace bc 
{
  namespace 
  {
    constexpr AchievementDef kAchievements[] = 
    {
      {"first_bull", "Первый бык"},
      {"bull_paradise", "Бычий рай"},
      {"from_scratch", "Это было просто"},
      {"try_harder", "Трайхардер"},
      {"into_history", "Это войдёт в историю"},
      {"marathon", "Марафонец"},
      {"digit_collector", "Коллекционер"},
      {"repeat_after_me", "Повторюшка"},
      {"no_chance", "Без шансов"},
    };
    constexpr unsigned kAllDigitBulls = 0x3FF;  // биты 0-9
  }

  // Возвращает указатель на начало статического каталога видимых наград.
  const AchievementDef* achievements() noexcept 
  {
    return kAchievements;
  }

  // Возвращает размер каталога, чтобы его можно было обойти по индексу.
  std::size_t achievementCount() noexcept 
  {
    return sizeof(kAchievements) / sizeof(kAchievements[0]);
  }

  // Проверяет первый бык, общее число попыток, одиночный марафон и набор цифр.
  std::vector<AchievementId> onEvent(const PlayerCounters& c, const AttemptScored& e) 
  {
    std::vector<AchievementId> ids;
    if (e.bulls >= 1) ids.push_back("first_bull");

    if (c.totalAttempts >= 100) ids.push_back("try_harder");

    if (e.mode == EventMode::Single && c.maxRoundAttempts >= 15) ids.push_back("marathon");

    if (c.digitBullMask == kAllDigitBulls) ids.push_back("digit_collector");

    return ids;
  }

  // Проверяет победу без коров, половину лимита с округлением вверх, пресет и повторы.
  std::vector<AchievementId> onEvent(const PlayerCounters&, const GameWon& e) 
  {
    std::vector<AchievementId> ids;
    if (!e.anyCows) ids.push_back("bull_paradise");

    if (e.limit > 0 && e.attempts <= (e.limit + 1) / 2) ids.push_back("from_scratch");

    if (e.presetId && std::string_view(e.presetId) == "master") ids.push_back("into_history");

    if (e.repeat) ids.push_back("repeat_after_me");

    return ids;
  }

  // Возвращает награду, если победитель взял два раунда.
  std::vector<AchievementId> onEvent(const PlayerCounters&, const MatchWon& e) 
  {
    std::vector<AchievementId> ids;
    if (e.winnerRounds >= 2) ids.push_back("no_chance");
    return ids;
  }

}
