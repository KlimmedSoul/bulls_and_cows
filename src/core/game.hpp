#pragma once

/// \file
/// Состояние одной партии: агрегат GameState и свободные функции к нему.

#include <cstddef>
#include <random>
#include <string>
#include <vector>

#include "core/feedback.hpp"
#include "core/rules.hpp"
#include "core/score.hpp"

namespace bc {

/// \brief Состояние одной партии «Быки и коровы». Простой агрегат,
///        поля открыты, инкапсуляции нет.
///
/// Контракт-инварианты (поддерживаются свободными функциями ниже,
/// самим типом не контролируются):
///  - config корректна, secret — цифровая строка длины config.length;
///  - записи history создаются только attempt(): каждый успешный вызов
///    attempt() добавляет ровно одну запись в конец history;
///  - attempt() при невалидном guess или уже завершённой партии бросает
///    исключение и НЕ мутирует состояние;
///  - isFinished(game) == true  <=>  !history.empty() &&
///        history.back().score.bulls == config.length.
///
/// \attention Поле secret существует для логики ядра и ИИ-отгадчика.
/// UI-слой НЕ должен читать его до конца партии: игроку доступны только
/// оценки Score, возвращённые attempt().
struct GameState {
  /// Конфигурация партии.
  GameConfig config;
  /// Загаданная цифровая последовательность (не показывать игроку до
  /// завершения партии).
  std::string secret;
  /// История попыток в порядке их выполнения.
  std::vector<Feedback> history;
};

/// \brief Начинает новую партию и загадывает секрет.
/// \param cfg Конфигурация партии.
/// \param rng Источник случайности для генерации секрета.
/// \throws std::invalid_argument, если cfg некорректна.
GameState createGame(const GameConfig& cfg, std::mt19937& rng);

/// \brief Оценивает попытку игрока и дописывает её в history.
/// \param game Изменяемая партия.
/// \param guess Попытка: только цифры, длина равна game.config.length.
/// \throws std::logic_error, если партия уже завершена;
///         std::invalid_argument при некорректном guess.
///         В обоих случаях game не меняется.
/// \return Оценка этой попытки.
Score attempt(GameState& game, const std::string& guess);

/// \brief Угадана ли последовательность полностью.
bool isFinished(const GameState& game) noexcept;

/// \brief Число сделанных попыток.
std::size_t attemptCount(const GameState& game) noexcept;

}  // namespace bc
