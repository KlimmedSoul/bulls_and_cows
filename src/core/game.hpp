#pragma once

#include <cstddef>
#include <random>
#include <string>
#include <vector>

#include "core/feedback.hpp"
#include "core/rules.hpp"
#include "core/score.hpp"

namespace bc {

/// Состояние одной партии. Простой агрегат; инварианты ниже поддерживаются
/// свободными функциями и самим типом не контролируются:
///  - UI НЕ читает secret до конца партии: игроку доступны только оценки Score;
///  - attempt() при исключении НЕ мутирует состояние;
///  - каждый успешный attempt() добавляет ровно одну запись в конец history;
///  - isFinished == (history.back().score.bulls == config.length).
struct GameState {
  GameConfig config;
  std::string secret;
  std::vector<Feedback> history;
};

/// Начинает новую партию. Secret непустой — секрет явный (проверка
/// isValidSecret), иначе случайный из rng.
/// \throws std::invalid_argument при некорректной cfg или secret под неё.
GameState createGame(const GameConfig& cfg, std::mt19937& rng,
                    const std::string& secret = {});

/// Оценивает попытку и дописывает её в history.
/// \throws std::logic_error (партия завершена) или std::invalid_argument
/// (некорректный guess); в обоих случаях game не меняется.
Score attempt(GameState& game, const std::string& guess);

bool isFinished(const GameState& game) noexcept;

std::size_t attemptCount(const GameState& game) noexcept;

}  // namespace bc
