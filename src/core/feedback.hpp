#pragma once

#include <random>
#include <string>
#include <vector>

#include "core/rules.hpp"
#include "core/score.hpp"

namespace bc {

/// \brief Одна завершённая попытка: ввод игрока и его оценка.
struct Feedback {
  /// Строка попытки, как её ввёл игрок.
  std::string guess;
  /// Результат оценки этой попытки.
  Score score;
};

/// \brief Состояние одной партии «Быки и коровы».
///
/// Хранит загаданный секрет, историю попыток и их счётчик. Класс не связан
/// с UI и не бросает исключений кроме нарушения контракта вызова.
class Game {
 public:
  /// \brief Начинает новую партию и загадывает секрет.
  /// \param cfg Конфигурация партии.
  /// \param rng Источник случайности для генерации секрета.
  /// \throws std::invalid_argument, если cfg некорректна.
  Game(const GameConfig& cfg, std::mt19937& rng);

  /// \brief Загаданная последовательность.
  const std::string& secret() const noexcept { return secret_; }

  /// \brief Текущая конфигурация партии.
  const GameConfig& config() const noexcept { return config_; }

  /// \brief Делает попытку и возвращает её оценку.
  /// \param guess Попытка: только цифры, длина равна config().length.
  /// \throws std::invalid_argument при некорректном guess.
  /// \throws std::logic_error, если партия уже завершена.
  Score attempt(const std::string& guess);

  /// \brief Угадан ли секрет (ноль быков ещё не означает конца игры —
  ///         завершением считается полностью угаданная последовательность).
  bool finished() const noexcept;

  /// \brief История всех попыток в порядке их выполнения.
  const std::vector<Feedback>& attempts() const noexcept {
    return attempts_;
  }

  /// \brief Число сделанных попыток.
  int attemptCount() const noexcept {
    return static_cast<int>(attempts_.size());
  }

 private:
  GameConfig config_;
  std::string secret_;
  std::vector<Feedback> attempts_;
};

}  // namespace bc
