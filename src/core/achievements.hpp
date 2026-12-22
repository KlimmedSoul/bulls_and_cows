// Типы достижений, накопительные счётчики и события игры для проверки условий выдачи.

#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace bc 
{

  using AchievementId = std::string_view;

  struct AchievementDef 
  {
    const char* id;
    const char* title;
    const char* desc;
  };

  const AchievementDef* achievements() noexcept;

  std::size_t achievementCount() noexcept;

  struct PlayerCounters 
  {
    int totalAttempts = 0;
    int maxRoundAttempts = 0;
    // Бит с номером цифры хранит, была ли она быком хотя бы в одной попытке.
    unsigned digitBullMask = 0;
  };

  enum class EventMode { Single, Hotseat };

  struct AttemptScored 
  {
    int bulls = 0;
    EventMode mode = EventMode::Single;
    unsigned digitBulls = 0;
  };

  struct GameWon 
  {
    int attempts = 0;
    int limit = 0;
    bool repeat = false;
    const char* presetId = "";
    bool anyCows = false;
  };

  struct MatchWon 
  {
    int winnerRounds = 0;
  };

  struct SaveTampered {};

  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const AttemptScored& event);
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const GameWon& event);
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const MatchWon& event);
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const SaveTampered& event);

}
