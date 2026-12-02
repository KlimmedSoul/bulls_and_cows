#include "core/candidates.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string_view>

namespace bc {
namespace {

// Цифровая строка длиной len (len ∈ [2, 10]) в упакованный вид:
//  code — 4 бита на позицию (цифра i в nibble i);
//  mask — 4 бита на цифру (число вхождений d в nibble d, ≤ 10 < 16).
bool pack(std::string_view s, int len, std::uint64_t& code,
          std::uint64_t& mask) {
  if (static_cast<int>(s.size()) != len) {
    return false;
  }
  code = 0;
  mask = 0;
  std::array<int, 10> counts{};
  for (int i = 0; i < len; ++i) {
    const char ch = s[static_cast<std::size_t>(i)];
    if (ch < '0' || ch > '9') {
      return false;
    }
    const int d = ch - '0';
    code |= static_cast<std::uint64_t>(d) << (4 * i);
    ++counts[d];
  }
  for (int d = 0; d < 10; ++d) {
    mask |= static_cast<std::uint64_t>(counts[d]) << (4 * d);
  }
  return true;
}

int popcount64(std::uint64_t x) {
  x -= (x >> 1) & 0x5555'5555'5555'5555ull;
  x = (x & 0x3333'3333'3333'3333ull) + ((x >> 2) & 0x3333'3333'3333'3333ull);
  x = (x + (x >> 4)) & 0x0f0f'0f0f'0f0f'0f0full;
  return static_cast<int>((x * 0x0101'0101'0101'0101ull) >> 56);
}

// Тот же счёт, что bc::evaluate: Σ_d min(g_d, s_d) = быки + коровы, т.к.
// быковая позиция вычитается из остатка обеих сторон на одном и том же d.
inline Score scorePacked(std::uint64_t gcode, std::uint64_t gmask,
                         std::uint64_t scode, std::uint64_t smask, int len) {
  const std::uint64_t low =
      0x1111'1111'1111'1111ull >> (4 * (16 - len));  // младшие биты nibble'ов
  const std::uint64_t x = gcode ^ scode;
  const std::uint64_t nz = (x | (x >> 1) | (x >> 2) | (x >> 3)) & low;
  Score s;
  s.bulls = len - popcount64(nz);
  int overlap = 0;
  for (int d = 0; d < 10; ++d) {
    const int g = static_cast<int>((gmask >> (4 * d)) & 0xFu);
    const int c = static_cast<int>((smask >> (4 * d)) & 0xFu);
    overlap += g < c ? g : c;
  }
  s.cows = overlap - s.bulls;
  return s;
}

// Выборка k различных индексов из [0, total): выдача с отметкой уже занятых
// «эпохой» вызова — проверка повтора O(1) без хешей и сортировок; коллизии
// редки (k ≪ total), повторный draw — доли процента. k ≥ total — все.
void sampleIndices(std::size_t total, std::size_t k, std::mt19937& rng,
                   std::vector<std::size_t>& out) {
  out.clear();
  if (k >= total) {
    out.resize(total);
    for (std::size_t i = 0; i < total; ++i) {
      out[i] = i;
    }
    return;
  }
  out.reserve(k);
  // used[t] == epoch, если индекс t уже взят в текущем вызове.
  thread_local std::vector<std::uint32_t> used;
  thread_local std::uint32_t epoch = 0;
  if (used.size() < total) {
    used.resize(total, 0);
  }
  if (++epoch == 0) {  // переполнение счётчика: сброс всех отметок
    std::fill(used.begin(), used.end(), 0);
    epoch = 1;
  }
  std::uniform_int_distribution<std::size_t> dist(0, total - 1);
  while (out.size() < k) {
    const std::size_t t = dist(rng);
    if (used[t] == epoch) {
      continue;
    }
    used[t] = epoch;
    out.push_back(t);
  }
}

// Σ n_v² по классам вердиктов хода (gcode, gmask) против упакованных
// кандидатов; классы — в classSizes (обнуляются на входе). Частичная сумма
// монотонна, поэтому при sum ≥ abandonAt (порог вызывающего, -1 — без
// отказа) итог уже не может попасть в число лучших — возврат -1.
long long splitSum(const std::vector<std::uint64_t>& codes,
                   const std::vector<std::uint64_t>& masks,
                   std::uint64_t gcode, std::uint64_t gmask, int len,
                   long long abandonAt, std::vector<int>& classSizes) {
  std::fill(classSizes.begin(), classSizes.end(), 0);
  long long sum = 0;
  for (std::size_t i = 0; i < codes.size(); ++i) {
    const Score s = scorePacked(gcode, gmask, codes[i], masks[i], len);
    int& n = classSizes[static_cast<std::size_t>(s.bulls * 11 + s.cows)];
    sum += 2 * n + 1;  // (n+1)² - n²
    ++n;
    if (abandonAt >= 0 && sum >= abandonAt) {
      return -1;
    }
  }
  return sum;
}

// Вставка оценённого хода в массив k лучших (сортировка вставкой по
// возрастанию суммы). Худший из k лучших вытесняется.
void insertBest(long long sum, std::size_t idx, std::size_t k,
                std::size_t& found, std::vector<long long>& sums,
                std::vector<std::size_t>& idxs) {
  if (found == k && sum >= sums[k - 1]) {
    return;
  }
  std::size_t pos = found == k ? k - 1 : found;
  while (pos > 0 && sums[pos - 1] > sum) {
    sums[pos] = sums[pos - 1];
    idxs[pos] = idxs[pos - 1];
    --pos;
  }
  sums[pos] = sum;
  idxs[pos] = idx;
  if (found < k) {
    ++found;
  }
}

void genWithoutRepeats(int pos, int len, std::uint32_t used, std::string& cur,
                       std::vector<std::string>& out) {
  if (pos == len) {
    out.push_back(cur);
    return;
  }
  for (int d = 0; d <= 9; ++d) {
    if ((used & (1u << d)) != 0) {
      continue;
    }
    cur.push_back(static_cast<char>('0' + d));
    genWithoutRepeats(pos + 1, len, used | (1u << d), cur, out);
    cur.pop_back();
  }
}

}  // namespace

std::size_t countSecrets(const GameConfig& cfg) {
  validateGameConfig(cfg);
  std::size_t n = 1;
  if (cfg.allowRepeat) {
    for (int i = 0; i < cfg.length; ++i) {
      n *= 10;
    }
  } else {
    for (int i = 0; i < cfg.length; ++i) {
      n *= static_cast<std::size_t>(10 - i);
    }
  }
  return n;
}

std::vector<std::string> allSecrets(const GameConfig& cfg) {
  validateGameConfig(cfg);
  const std::size_t n = countSecrets(cfg);
  if (n > kMaxSecrets) {
    throw std::length_error("bc::allSecrets: too many secrets for " +
                            std::to_string(cfg.length) +
                            (cfg.allowRepeat ? " digits with repeats"
                                             : " digits without repeats"));
  }

  std::vector<std::string> out;
  out.reserve(n);
  if (cfg.allowRepeat) {
    std::string cur(static_cast<std::size_t>(cfg.length), '0');
    for (std::size_t i = 0; i < n; ++i) {
      out.push_back(cur);
      for (int p = cfg.length - 1; p >= 0; --p) {
        if (cur[static_cast<std::size_t>(p)] == '9') {
          cur[static_cast<std::size_t>(p)] = '0';
        } else {
          ++cur[static_cast<std::size_t>(p)];
          break;
        }
      }
    }
  } else {
    std::string cur;
    cur.reserve(static_cast<std::size_t>(cfg.length));
    genWithoutRepeats(0, cfg.length, 0, cur, out);
  }
  return out;
}

void filterConsistent(const std::vector<std::string>& space,
                      std::vector<std::uint32_t>& live, const Feedback& fb) {
  const GameConfig cfg{static_cast<int>(fb.guess.size()), true};
  if (!isValidGameConfig(cfg)) {
    throw std::invalid_argument(
        "bc::filterConsistent: guess length must be in [2, 10]");
  }
  std::uint64_t gcode = 0;
  std::uint64_t gmask = 0;
  if (!pack(fb.guess, cfg.length, gcode, gmask)) {
    throw std::invalid_argument("bc::filterConsistent: guess must be digits");
  }

  const int len = cfg.length;
  std::vector<std::uint32_t> kept;
  kept.reserve(live.size());
  for (const std::uint32_t i : live) {
    // Сыгранный ход не мог быть секретом (иначе партия уже выиграна), а его
    // вердикт согласуется с ним самим — исключаем, чтобы ИИ не повторял ход.
    if (space[i] == fb.guess) {
      continue;
    }
    std::uint64_t scode = 0;
    std::uint64_t smask = 0;
    // Кандидаты приходят из allSecrets — повторная pack только как проверка
    // контракта; сбой считаем несогласованным.
    if (!pack(space[i], len, scode, smask)) {
      continue;
    }
    const Score got = scorePacked(gcode, gmask, scode, smask, len);
    if (got.bulls == fb.score.bulls && got.cows == fb.score.cows) {
      kept.push_back(i);
    }
  }
  live.swap(kept);
}

std::string pickRandomConsistent(const std::vector<std::string>& space,
                                 const std::vector<std::uint32_t>& live,
                                 std::mt19937& rng) {
  if (live.empty()) {
    return {};
  }
  std::uniform_int_distribution<std::size_t> dist(0, live.size() - 1);
  return space[live[dist(rng)]];
}

std::string pickExpectedSplit(const std::vector<std::string>& space,
                              const std::vector<std::uint32_t>& live,
                              const AiBudget& budget,
                              const std::vector<std::string>& play,
                              std::mt19937& rng) {
  if (live.empty()) {
    return {};
  }
  if (live.size() <= 2) {
    return space[live.front()];
  }

  const int len = static_cast<int>(space.front().size());
  // Буферы упакованных кандидатов переиспользуются между вызовами.
  thread_local std::vector<std::uint64_t> codes;
  thread_local std::vector<std::uint64_t> masks;
  codes.resize(live.size());
  masks.resize(live.size());
  for (std::size_t i = 0; i < codes.size(); ++i) {
    if (!pack(space[live[i]], len, codes[i], masks[i])) {
      throw std::invalid_argument(
          "bc::pickExpectedSplit: candidate must be digits");
    }
  }

  // Бюджет пар сжимает пул на огромных live: оценивается ≈ pairCap пар,
  // время хода ограничено (замер (6, повторы): 13M пар ≈ 160 мс ≤ 500 мс
  // на core 0). poolCap — твёрдый кап уровня: «Средний» 300, «Мастер» 1500.
  constexpr std::size_t kPoolMin = 12;
  std::size_t pool = (budget.pairCap + codes.size() - 1) / codes.size();
  if (pool > budget.poolCap) {
    pool = budget.poolCap;
  }
  if (pool < kPoolMin) {
    pool = kPoolMin;
  }

  // Пул: половина — согласованные кандидаты, половина — пробные ходы из
  // всего space (пересечения безвредны); уже сыгранные ходы исключены —
  // повтор вердикта был бы потерянным ходом.
  const std::size_t kc = pool / 2 < codes.size() ? pool / 2 : codes.size();
  const std::size_t kg = pool - kc;
  thread_local std::vector<std::size_t> candSample;
  thread_local std::vector<std::size_t> guessSample;
  sampleIndices(codes.size(), kc, rng, candSample);
  sampleIndices(space.size(), kg, rng, guessSample);
  if (!play.empty()) {
    // Сыгранных ходов за партию десятки — простой линейный поиск.
    thread_local std::vector<std::size_t> kept;
    kept.clear();
    for (const std::size_t i : guessSample) {
      bool played = false;
      for (const std::string& p : play) {
        if (p == space[i]) {
          played = true;
          break;
        }
      }
      if (!played) {
        kept.push_back(i);
      }
    }
    guessSample.swap(kept);
  }

  // Критерий — ожидаемый остаток при равномерном приоритете, с точностью
  // до множителя = Σ n_v² по классам вердиктов. Хранятся budget.topK лучших
  // ходов («Мастер»: topK = 1, точный argmin; «Средний»: выбор из нескольких
  // лучших — конструктивно чуть более слабый ход). Ранний отказ splitSum
  // идёт по сумме k-го лучшего: отказанный ход заведомо не строже, а его
  // итоговая сумма не меньше текущей — в топ-k он попасть не может.
  std::size_t topK = budget.topK == 0 ? 1 : budget.topK;
  if (topK > candSample.size() + guessSample.size()) {
    topK = candSample.size() + guessSample.size();
  }
  thread_local std::vector<long long> bestSums;
  thread_local std::vector<std::size_t> bestIdxs;
  bestSums.resize(topK);
  bestIdxs.resize(topK);
  std::size_t found = 0;

  thread_local std::vector<int> classSizes;
  if (classSizes.size() != 121) {
    classSizes.resize(121);  // класс быков/коров: bulls*11+cows, ≤ 10
  }

  for (const std::size_t ci : candSample) {
    const long long abandon = found == topK ? bestSums[topK - 1] : -1;
    const long long r = splitSum(codes, masks, codes[ci], masks[ci], len,
                                 abandon, classSizes);
    if (r >= 0) {
      insertBest(r, live[ci], topK, found, bestSums, bestIdxs);
    }
  }
  for (const std::size_t gi : guessSample) {
    std::uint64_t gcode = 0;
    std::uint64_t gmask = 0;
    if (!pack(space[gi], len, gcode, gmask)) {
      continue;  // недопустимая подсказка не участвует в выборе
    }
    const long long abandon = found == topK ? bestSums[topK - 1] : -1;
    const long long r =
        splitSum(codes, masks, gcode, gmask, len, abandon, classSizes);
    if (r >= 0) {
      insertBest(r, gi, topK, found, bestSums, bestIdxs);
    }
  }

  if (topK == 1 || found < 2) {
    return space[bestIdxs[0]];
  }
  std::uniform_int_distribution<std::size_t> pick(0, found - 1);
  return space[bestIdxs[pick(rng)]];
}

}  // namespace bc
