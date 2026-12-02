#pragma once

#include <string>

#include "core/stats.hpp"

/// Хранилище статистики слоя моста: канонический json + конверт
/// {"data":<json>,"sig":"<hex HMAC-SHA256>"}. Ядро про подпись не знает.
/// Ключ лежит в приложении, поэтому защита — от быстрой ручной правки
/// файла, не от целевого реверса (честное ограничение из ТЗ).
namespace store {

struct LoadResult {
  bc::Stats stats;
  bool tampered = false;  // не сошёлся sig или битый json — данные НЕдействительны
};

/// BC_STATS_PATH (переопределение для смоуков/ревью) или AppDataLocation/stats.json.
std::string statsFilePath();

/// Нет файла — пусто, tampered=false; иначе проверка sig, при несовпадении —
/// пусто и tampered=true.
LoadResult loadStats();

/// Перезапись подписанным конвертом (порядок полей канонический). false — IOError.
bool saveStats(const bc::Stats& stats);

}  // namespace store
