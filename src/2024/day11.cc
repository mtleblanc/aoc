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

constexpr auto PowersOf10 = []()
{
    constexpr auto N = std::numeric_limits<long>::digits10 + 1;
    auto ret = std::array<long, N>{};
    ret[0] = 1L;
    for (auto i = 1; i < isize(ret); ++i)
    {
        ret[i] = Base * ret[i - 1];
    }
    return ret;
}();

constexpr auto base10Digits(long n)
{
    return rg::count_if(PowersOf10, [=](auto pow) { return pow <= n; });
}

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
        flip();
    }

    constexpr auto addToNext(long n, long count) -> void
    {
        if (0 <= n && n < DenseCount)
        {
            nextDense[n] += count;
        }
        else
        {
            // no deduplicating, values usually end up in dense after a couple steps and get deduplicated there, making
            // the gains marginal for the relatively high cost of deduplication (eg sort + unique, map instead of
            // vector, etc)
            nextSparse.emplace_back(n, count);
        }
    }

    constexpr auto flip() -> void
    {
        std::swap(dense, nextDense);
        std::swap(sparse, nextSparse);
        nextSparse.clear();
        rg::fill(nextDense, 0);
    }

    constexpr auto processSingle(std::tuple<long, long> p)
    {
        auto [n, count] = p;
        if (count == 0)
        {
            return;
        }
        if (n == 0)
        {
            addToNext(1, count);
            return;
        }
        auto digits = base10Digits(n);
        if (digits % 2 == 0)
        {
            auto divisor = PowersOf10[digits / 2];
            addToNext(n / divisor, count);
            addToNext(n % divisor, count);
            return;
        }
        addToNext(n * Multiplier, count);
    }

    constexpr auto blink(int n)
    {
        for (auto _ : vw::iota(0, n))
        {
            rg::for_each(dense | vw::enumerate, [&](auto p) { processSingle(p); });
            rg::for_each(sparse, [&](auto p) { processSingle(p); });
            flip();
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

    stones.blink(P1Steps);
    sol.part1 = stones.total();
    stones.blink(P2Steps);
    sol.part2 = stones.total();
    return sol;
}
} // namespace aoc
