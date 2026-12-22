#pragma once

namespace bc 
{
  
  enum class Emotion { Gloating, Doubtful, Angry, Crying, Mocking };
  
  Emotion reactTo(int bulls, int cows) noexcept;
  
  Emotion reactTo(bool playerGuessed) noexcept;
  
}
