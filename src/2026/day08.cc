#include "aoc.hh"
#include <cassert>
#include <cmath>
#include <ctre.hpp>
#include <ranges>

/* https://adventofcode.com/2026/day/8
 *
 * NB: The problem uses 1-based indices, but the solution uses 0-based for simplified equations
 */
namespace aoc
{
constexpr size_t Y = 2026;
constexpr size_t D = 8;
template <> struct SolutionType<Y, D>
{
    using type = StringSolution;
};
using Solution = Solution_t<Y, D>;

namespace
{

/**
 * Returns largest n such that n*(n+1)/2 <= t
 */
constexpr auto triangularRoot(long t)
{
    if consteval
    {
        auto hi = t;
        auto lo = 0L;
        while (hi > lo)
        {
            auto mid = (hi + lo + 1) / 2;
            if (mid + 1 <= 2 * t / mid)
            {
                lo = mid;
            }
            else
            {
                hi = mid - 1;
            }
        }
        return lo;
    }
    else
    {
        // Completing the square, n*(n+1)/2 <= t <=> (2n+1)^2 <= 8t+1
        // NB this is only precise to 53 bits, 100T from the problem is fine, but could fail at 1Q
        // NOLINTNEXTLINE
        return static_cast<long>((std::sqrt(8. * t + 1) - 1) / 2);
    }
}

/**
 * Computes the orignal index used for the gth generated character
 * password[seedLength + g] == password[source(g)]
 */
constexpr auto source(long g)
{
    // in step n, n+1 characters are generated, so there have been T(n) previously generated numbers
    auto n = triangularRoot(g);
    // the ith generated character in step n is password[2*n - i]
    // i = g - triangular(n)
    // 2*n - i == 2*n - g + n*(n+1)/2 == n*(n+5)/2 - g
    // NOLINTNEXTLINE
    return n * (n + 5) / 2 - g;
}

constexpr auto originalIndex(long seedLength, long dst)
{
    assert(seedLength > 1);
    while (dst >= seedLength)
    {
        dst = source(dst - seedLength);
    }
    return dst;
}

constexpr auto password(std::string_view seed, long start, long length)
{
    return std::views::iota(start, start + length) |
           std::views::transform([=](auto dst)
                                 { return seed[originalIndex(std::ssize(seed), dst)]; }) |
           std::ranges::to<std::string>();
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    constexpr auto P2Offset = 100'000'000'000'000;
    auto lines = readAllLines(input);
    auto seed = ctre::match<R"(Seed: (\w+))">(lines[0]).get<1>().to_string();
    auto start = ctre::match<R"(Password start: (\d+))">(lines[1]).get<1>().to_number() - 1;
    auto len = ctre::match<R"(Password length: (\d+))">(lines[2]).get<1>().to_number();

    return {password(seed, start, len), password(seed, start + P2Offset, len)};
}
} // namespace aoc
