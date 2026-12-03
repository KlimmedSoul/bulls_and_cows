#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace bc {

/// Стабильный ключ достижения из таблицы (08-achievements.md).
using AchievementId = std::string_view;

struct AchievementDef {
  const char* id;
  const char* title;
  const char* desc;
};

/// Таблица определений в порядке объявлений (он же — порядок тайлов в UI).
const AchievementDef* achievements() noexcept;

std::size_t achievementCount() noexcept;

/// Счётчики за сессию; обновляет их вызывающий (мост), onEvent читает уже
/// с учётом текущего события. В сохранение не пишутся — факт выдачи
/// достижений и есть персистентный результат.
struct PlayerCounters {
  int totalAttempts = 0;      // попытки во всех режимах
  int maxRoundAttempts = 0;   // максимум попыток в одной партии режима A
  unsigned digitBullMask = 0; // биты 0-9: цифра хотя бы раз побывала быком
};

/// Режим источника события: одиночная партия или раунд хот-сита
/// (режим «я загадываю» удалён из игры 2026-12-02).
enum class EventMode { Single, Hotseat };

struct AttemptScored {
  int bulls = 0;
  EventMode mode = EventMode::Single;
  unsigned digitBulls = 0;  // биты цифр, ставших быками на этой попытке
};

struct GameWon {
  int attempts = 0;
  int limit = 0;              // 0 — лимита не было
  bool repeat = false;        // партия с разрешёнными повторами
  const char* presetId = "";  // точный пресет настроек, "" — вручную
  bool anyCows = false;       // хотя бы в одной попытке партии была корова
};

struct MatchWon {
  int winnerRounds = 0;  // раундов матча, взятых победителем
};

/// Факт «сохранение подделано» (HMAC-проверка не прошла), полей нет.
struct SaveTampered {};

/// Кому выдать из события: чистая функция, счётчики НЕ мутирует и не знает,
/// что уже выдавалось (фильтр once — на стороне моста). Детерминирована,
/// без времени и Qt.
std::vector<AchievementId> onEvent(const PlayerCounters& counters, const AttemptScored& event);
std::vector<AchievementId> onEvent(const PlayerCounters& counters, const GameWon& event);
std::vector<AchievementId> onEvent(const PlayerCounters& counters, const MatchWon& event);
std::vector<AchievementId> onEvent(const PlayerCounters& counters, const SaveTampered& event);

}  // namespace bc
