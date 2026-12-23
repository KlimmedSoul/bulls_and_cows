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

  // Число быков в принятой попытке.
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

  // Число раундов, зачтённых победителю матча.
  struct MatchWon 
  {
    int winnerRounds = 0;
  };

  // Проверяет первый бык, общее число попыток и набор цифр.
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const AttemptScored& event);
  // Проверяет марафон и условия наград за победу.
  std::vector<AchievementId> onEvent(const RoundFinished& event);
  // Возвращает награду, если победитель взял два раунда.
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const MatchWon& event);

}
