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
    const char* desc;
  };

  // Возвращает указатель на начало статического каталога видимых наград.
  const AchievementDef* achievements() noexcept;

  // Возвращает размер каталога, чтобы его можно было обойти по индексу.
  std::size_t achievementCount() noexcept;

  // Накопленные показатели обновляются мостом перед проверкой событий.
  struct PlayerCounters 
  {
    int totalAttempts = 0;
    int maxRoundAttempts = 0;
    // Бит с номером цифры хранит, была ли она быком хотя бы в одной попытке.
    unsigned digitBullMask = 0;
  };

  enum class EventMode { Single, Hotseat };

  // Текущий режим, число быков и сведения о цифрах для обработчика попытки.
  struct AttemptScored 
  {
    int bulls = 0;
    EventMode mode = EventMode::Single;
    unsigned digitBulls = 0;
  };

  // Снимок завершённой успешной партии для проверки наград за победу.
  struct GameWon 
  {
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

  // Событие, которое мост создаёт после ошибки чтения или проверки профиля.
  struct SaveTampered {};

  // Проверяет первый бык, общее число попыток, одиночный марафон и набор цифр.
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const AttemptScored& event);
  // Проверяет победу без коров, половину лимита с округлением вверх, пресет и повторы.
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const GameWon& event);
  // Возвращает награду, если победитель взял два раунда.
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const MatchWon& event);
  // Возвращает служебный ID события неверного сохранения.
  std::vector<AchievementId> onEvent(const PlayerCounters& counters, const SaveTampered& event);

}
