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
      {"first_bull", "Первый бык", "Первая попытка хотя бы с одним быком"},
      {"bull_paradise", "Бычий рай", "Победить в партии без единой коровы"},
      {"from_scratch", "Это было просто", "Победить, уложившись в половину лимита попыток"},
      {"try_harder", "Трайхардер", "Суммарно сделать 100 попыток"},
      {"into_history", "Это войдёт в историю", "Победить в пресете «Мастер»"},
      {"marathon", "Марафонец", "Сыграть партию в 15 попыток и больше"},
      {"digit_collector", "Коллекционер", "Каждая цифра 0-9 побывала быком"},
      {"repeat_after_me", "Повторюшка", "Победить в партии с включёнными повторами цифр"},
      {"no_chance", "Без шансов", "Выиграть матч в хот-сите 2:0 по раундам"},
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

  // Возвращает служебный ID события неверного сохранения.
  std::vector<AchievementId> onEvent(const PlayerCounters&, const SaveTampered&) 
  {
    return {"where_am_i"};
  }

}
