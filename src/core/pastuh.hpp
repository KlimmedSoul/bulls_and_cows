// Эмоции пастуха и функции выбора реакции на попытку или итог одиночной партии.

#pragma once

namespace bc 
{
  
  // Порядок совпадает с массивами изображений и реплик в QML.
  enum class Emotion { Gloating, Doubtful, Angry, Crying, Mocking };
  
  Emotion reactTo(int bulls, int cows) noexcept;
  
  Emotion reactTo(bool playerGuessed) noexcept;
  
}
