#include "core/pastuh.hpp"

namespace bc {

Emotion reactTo(int bulls, int cows) noexcept {
  if (bulls > 0)
    return Emotion::Angry;  // приоритет быка: Б>0 и К>0 — злится
  if (cows > 0)
    return Emotion::Doubtful;
  return Emotion::Gloating;
}

Emotion reactTo(bool playerGuessed) noexcept {
  return playerGuessed ? Emotion::Crying : Emotion::Mocking;
}

}  // namespace bc
