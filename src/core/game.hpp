// Состояние одной партии и операции над ним. Партия хранит настройки, загаданное число и принятые попытки.

#pragma once

#include <random>
#include <string>
#include <vector>

#include "core/feedback.hpp"
#include "core/rules.hpp"
#include "core/score.hpp"

namespace bc 
{

  struct GameState 
  {
    GameConfig config;
    std::string secret;
    std::vector<Feedback> history;
  };

  enum class GameResult { InProgress, Won, Lost };

  // Проверяет настройки и создаёт пустую историю. Для непустого аргумента secret проверяет заданное число.
  GameState createGame(const GameConfig& config, std::mt19937& rng, const std::string& secret = {});

  // Проверяет, что партия продолжается, рассчитывает быков|коров и добавляет успешную попытку.
  Score attempt(GameState& game, const std::string& guess);

  // По последней записи определяет победу, затем проверяет расход лимита. Нулевой лимит = бесконечное кол-во попыток.
  GameResult gameResult(const GameState& game) noexcept;

}