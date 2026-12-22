// Правила реакции пастуха. Выбирает эмоцию по быкам и коровам, а после партии по победе или поражению.

#include "core/pastuh.hpp"

namespace bc 
{

  Emotion reactTo(int bulls, int cows) noexcept 
  {
    if (bulls > 0) return Emotion::Angry;
    if (cows > 0) return Emotion::Doubtful;

    return Emotion::Gloating;
  }

  Emotion reactTo(bool playerGuessed) noexcept 
  {
    return playerGuessed ? Emotion::Crying : Emotion::Mocking;
  }

}
