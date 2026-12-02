#pragma once

#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "core/feedback.hpp"
#include "core/rules.hpp"

namespace bc {

/// Верхняя масса перебора для режима «игрок загадывает»: партии длиннее/с
/// большим пространством ИИ не ведёт (UI показывает ошибку).
inline constexpr std::size_t kMaxSecrets = 4'000'000;

/// Число допустимых секретов конфигурации.
/// \throws std::invalid_argument при некорректной cfg.
std::size_t countSecrets(const GameConfig& cfg);

/// Полный список допустимых секретов в лексикографическом порядке.
/// Кэшируется вызывающим на время партии.
/// \throws std::invalid_argument при некорректной cfg,
/// std::length_error при пространстве больше kMaxSecrets.
std::vector<std::string> allSecrets(const GameConfig& cfg);

/// Полный набор space неизменен за время партии; live — индексы секретов,
/// согласованных с историей вердиктов. Оставляет согласованные с fb и сам
/// ход fb.guess исключает (при не-победном вердикте он не секрет). При
/// ошибочном fb.guess live не меняет.
/// \throws std::invalid_argument при некорректном fb.guess.
void filterConsistent(const std::vector<std::string>& space,
                      std::vector<std::uint32_t>& live, const Feedback& fb);

/// Случайный согласованный кандидат (промах ИИ по бланчер-политике моста);
/// пустая строка, если кандидатов нет.
std::string pickRandomConsistent(const std::vector<std::string>& space,
                                 const std::vector<std::uint32_t>& live,
                                 std::mt19937& rng);

/// Бюджет жадного уровня — конструктивная сила «Среднего»/«Мастера» при
/// одном и том же критерии (ожидаемый остаток).
struct AiBudget {
  std::size_t poolCap;  // твёрдый кап оцениваемых за ход ходов-кандидатов
  std::size_t pairCap;  // кап пар оценок «ход × кандидат» за ход (время хода)
  std::size_t topK;     // 1 = точный argmin; k > 1 — равномерный выбор из
                        // k лучших оцененных ходов (упрощение уровня)
};

/// Жадный по ожидаемой информации: из пула согласованных кандидатов
/// (выборка из live в пределах budget) минимизируется Σ n_v² по классам
/// вердиктов n_v (ожидаемый остаток × |candidates|); среди найденных ходов
/// берётся лучший по budget.topK. Возврат всегда ∈ live — названный ход не
/// может противоречить уже известным вердиктам. Детерминирована от rng
/// (воспроизводимость при fixed seed). Кандидатов ≤ 2 — возвращается любой.
/// Аргумент maximize=false: тот же алгоритм, но минимизация Σ n_v²
/// ЗАМЕЩАЕТСЯ максимизацией — «анти-greedy», системно бестолковый вопрос
/// из пула. Tie-break, бюджеты и случайные выборки не меняются; ранний
/// отказ при maximize неприменим (частичная сумма — нижняя граница итога).
/// \throws std::invalid_argument при некорректных данных строк.
std::string pickExpectedSplit(const std::vector<std::string>& space,
                              const std::vector<std::uint32_t>& live,
                              const AiBudget& budget, std::mt19937& rng,
                              bool maximize = false);

}  // namespace bc
