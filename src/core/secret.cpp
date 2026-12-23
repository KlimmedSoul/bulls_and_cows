// Генерирует число нужной длины. При запрете повторов берёт цифры из перемешанного набора.

#include "core/secret.hpp"

#include <algorithm>
#include <array>

namespace bc 
{
  /*
    Проверяет настройки и генерирует число, равное длинне, указанной игроком, сохраняя ведущие нули.
    С повторами выбирает каждую цифру отдельно, без повторов перемешивает десять цифр и берёт префикс.
  */
  std::string generateSecret(const GameConfig& config, std::mt19937& rng) {
    validateGameConfig(config);

    std::string secret;
    secret.reserve(config.length);

    // Распределение покрывает десять символов с равной вероятностью. Каждый вызов даёт одну цифру.
    if (config.allowRepeat) 
    {
      std::uniform_int_distribution<int> digitDist(0, 9);

      for (int i = 0; i < config.length; ++i) 
      {
        secret.push_back(static_cast<char>('0' + digitDist(rng)));
      }
    } else 
    {
      std::array<char, 10> digits = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
      // Перемешиваем уникальные цифры целиком, поэтому префикс гарантированно без повторов.
      std::shuffle(digits.begin(), digits.end(), rng);
      secret.assign(digits.begin(), digits.begin() + config.length);
    }

    return secret;
  }

}
