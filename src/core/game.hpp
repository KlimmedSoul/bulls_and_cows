#pragma once

#include <random>
#include <string>
#include <vector>

#include "core/feedback.hpp"
#include "core/rules.hpp"
#include "core/score.hpp"

namespace bc {

struct GameState {
  GameConfig config;
  std::string secret;
  std::vector<Feedback> history;
};

enum class GameResult { InProgress, Won, Lost };

/// Пустой secret означает, что секрет нужно сгенерировать.
GameState createGame(const GameConfig& config, std::mt19937& rng,
                     const std::string& secret = {});

/// Добавляет попытку в историю только после успешной проверки.
Score attempt(GameState& game, const std::string& guess);

GameResult gameResult(const GameState& game) noexcept;

}  // namespace bc
