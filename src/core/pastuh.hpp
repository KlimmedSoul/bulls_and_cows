// Эмоции пастуха и функции выбора реакции на попытку или итог одиночной партии.

#pragma once

namespace bc 
{
  
  // Порядок совпадает с массивами изображений и реплик в QML.
  enum class Emotion { Gloating, Doubtful, Angry, Crying, Mocking };
  
  // Реагирует на промежуточную попытку. Бык имеет приоритет над коровой.
  Emotion reactTo(int bulls, int cows) noexcept;
  
  // Выбирает финальную эмоцию. Победа игрока вызывает плач, проигрыш вызывает насмешку.
  Emotion reactTo(bool playerGuessed) noexcept;
  
}
