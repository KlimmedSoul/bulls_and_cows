// Состояние одной партии и операции над ним. Партия хранит настройки, секрет и принятые попытки.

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

  GameState createGame(const GameConfig& config, std::mt19937& rng, const std::string& secret = {});

  Score attempt(GameState& game, const std::string& guess);

  GameResult gameResult(const GameState& game) noexcept;

}