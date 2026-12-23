// Типы достижений, накопительные счётчики и события игры для проверки условий выдачи.

#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace bc 
{

  using AchievementId = std::string_view;

  // Видимая запись каталога с постоянным ID и текстом для интерфейса.
  struct AchievementDef 
  {
    const char* id;
    const char* title;
  };

  // Возвращает указатель на начало статического каталога видимых наград.
  const AchievementDef* achievements() noexcept;

  // Возвращает размер каталога, чтобы его можно было обойти по индексу.
  std::size_t achievementCount() noexcept;

  // Накопленные показатели обновляются мостом перед проверкой событий.
  struct PlayerCounters 
  {
    int totalAttempts = 0;
    int maxRoundAttempts = 0;  // Сохраняется для совместимости профилей.
    // Бит с номером цифры хранит, была ли она быком хотя бы в одной попытке.
    unsigned digitBullMask = 0;
  };

  // Число быков в попытке.
  struct AttemptScored 
  {
    int bulls = 0;
  };

  // Данные завершённой одиночной партии или раунда матча.
  struct RoundFinished
  {
    bool solo = false;
    bool won = false;
    int attempts = 0;
    int limit = 0;
    bool repeat = false;
    const char* presetId = "";
    bool anyCows = false;
  };

  // Число раундов до победы.
  struct MatchWon 
  {
    int winnerRounds = 0;
  };

  // Проверяет "Первый бык", "Трайхардер", "Марафонец", "Коллекционер".
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const AttemptScored& event);
  // Проверяет "Марафонец", "Бычий рай", "Это было просто", "Это войдет в историю" и "Повторюшка".
  std::vector<AchievementId> onEvent(const RoundFinished& event);
  // Проверяет "Без шансов"
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const MatchWon& event);

}
