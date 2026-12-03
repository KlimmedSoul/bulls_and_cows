#pragma once

#include <string>

#include "core/stats.hpp"

/// Хранилище статистики слоя моста: канонический json + конверт
/// {"data":<json>,"sig":"<hex HMAC-SHA256>"}. Ядро про подпись не знает.
/// Ключ лежит в приложении, поэтому защита — от быстрой ручной правки
/// файла, не от целевого реверса (честное ограничение из ТЗ).
namespace store {

/// Настройки приложения в том же подписанном data-блоке (spec-pr-settings).
/// Дефолты — они же ответ на отсутствие/мусор поля в файле.
struct Settings {
  int volume = 100;                       // 0..100
  std::string resolution = "1280x720";    // пресет окна "WxH" (стандартные)
  bool fullscreen = false;
};

struct LoadResult {
  bc::Stats stats;
  Settings settings;  // старые сейвы без блока "settings" — дефолты, НЕ tampered
  bool tampered = false;  // не сошёлся sig или битый json — данные НЕдействительны
};

/// BC_STATS_PATH (переопределение для смоуков/ревью) или AppDataLocation/stats.json.
std::string statsFilePath();

/// Нет файла — пусто, tampered=false; иначе проверка sig, при несовпадении —
/// пусто и tampered=true.
LoadResult loadStats();

/// Перезапись подписанным конвертом (порядок полей канонический). false — IOError.
/// Настройки пишутся всегда вместе со статистикой (один файл-конверт).
bool saveStats(const bc::Stats& stats, const Settings& settings);

}  // namespace store
