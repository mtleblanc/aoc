#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <scn/scan.h>

/* https://adventofcode.com/2024/day/11
 */
namespace aoc
{
constexpr size_t YEAR = 2024;
constexpr size_t DAY = 11;
using Solution = Solution_t<YEAR, DAY>;

namespace
{
constexpr auto Base = 10L;
constexpr auto DenseCount = 1000L;
constexpr auto Multiplier = 2024L;
constexpr auto P1Steps = 25;
constexpr auto P2Steps = 50;

struct Stones
{
    using Dense = std::array<long, DenseCount>;
    using Sparse = std::vector<std::tuple<long, long>>;

    Dense dense{};
    Dense nextDense{};
    Sparse sparse;
    Sparse nextSparse;

    constexpr explicit Stones(const std::vector<long>& stones)
    {
        for (auto s : stones)
        {
            if (s < 0)
            {
                throw std::invalid_argument{"Negative stone numbers"};
            }
            addToNext(s, 1);
        }
        std::swap(dense, nextDense);
        std::swap(sparse, nextSparse);
    }

    constexpr static auto baseDigits(long n)
    {
        auto digits = 0;
        while (n)
        {
            ++digits;
            n /= Base;
        }
        return digits;
    }

    constexpr static auto next(long n) -> std::tuple<long, std::optional<long>>
    {
        if (n == 0)
        {
            return {1L, {}};
        }
        auto digits = baseDigits(n);
        if (digits % 2 == 0)
        {
            auto divisor = 1L;
            while (digits)
            {
                divisor *= Base;
                digits -= 2;
            }
            return {n / divisor, n % divisor};
        }
        return {n * Multiplier, {}};
    }

    constexpr auto addToNext(long n, long count) -> void
    {
        if (n < DenseCount)
        {
            nextDense[n] += count;
        }
        else
        {
            nextSparse.emplace_back(n, count);
        }
    }

    constexpr auto processSingle(std::tuple<long, long> p)
    {
        auto [n, count] = p;
        if (count == 0)
        {
            return;
        }
        auto [n1, n2] = next(n);
        addToNext(n1, count);
        if (n2)
        {
            addToNext(*n2, count);
        }
    }

    constexpr auto step()
    {
        rg::for_each(dense | vw::enumerate, [&](auto p) { processSingle(p); });
        rg::for_each(sparse, [&](auto p) { processSingle(p); });
        std::swap(dense, nextDense);
        std::swap(sparse, nextSparse);
        nextSparse.clear();
        rg::fill(nextDense, 0);
    }

    constexpr auto step(int n)
    {
        for (auto _ : vw::iota(0, n))
        {
            step();
        }
    }

    [[nodiscard]] constexpr auto total() const
    {
        return rg::fold_left(dense, 0L, plus) + rg::fold_left(sparse | vw::values, 0L, plus);
    }
};

} // namespace
template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    auto stones = Stones{readAll<long>(input)};
    auto sol = Solution{};

    stones.step(P1Steps);
    sol.part1 = stones.total();
    stones.step(P2Steps);
    sol.part2 = stones.total();
    return sol;
}
} // namespace aoc
