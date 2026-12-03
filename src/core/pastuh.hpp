#pragma once

namespace bc {

/// Эмоция пастуха-загадчика (ТЗ «Пастух»). Порядок значений — контракт с UI
/// (QML индексирует по нему таблицу реплик и svg), менять нельзя.
enum class Emotion { Gloating, Doubtful, Angry, Crying, Mocking };

/// Реакция на вердикт попытки: бык злит сильнее коровы, полный промах — ликование.
Emotion reactTo(int bulls, int cows) noexcept;

/// Реакция на исход партии: отгадал — пастух плачет, лимит исчерпан — хохочет.
Emotion reactTo(bool playerGuessed) noexcept;

}  // namespace bc
