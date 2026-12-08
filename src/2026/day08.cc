#include "aoc.hh"
#include <cassert>
#include <cmath>
#include <ctre.hpp>
#include <ranges>

/* https://adventofcode.com/2026/day/8
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 8;
template <> struct SolutionType<YEAR, DAY>
{
    using type = StringSolution;
};
using Solution = Solution_t<YEAR, DAY>;

namespace
{

// with n >= 1, 0 < i < n, password[n+i-1] == password[off + n*(n+1)/2 - i - 1]
constexpr auto cameFrom(long off, long dst)
{
    auto target = dst - off + 1;
    // solve target = n*(n+1)/2 - i with 0 <= i < n
    // n*(n+1)/2 >= target
    // n*(n+1) >= 2*target
    // (n+1)^2 > 2*target
    // n > sqrt(2*target) - 1
    //
    // n*(n+1)/2 - n < target
    // n*(n-1)/2 < target
    // n*(n-1) < 2*target
    // (n-1)^2 < 2*target (assuming n > 0)
    // n-1 < sqrt(2*target)
    // n < sqrt(2*target) + 1
    //
    // unless 2*target is a perfect square, this makes the candidates
    // n == floor(sqrt(2*target))
    // n == floor(sqrt(2*target)) + 1
    //
    // if 2*target is a perfect square, say m^2, we can check directly that
    // m*(m+1)/2 - m/2 == target, so n == m == sqrt(2*target)
    auto n = static_cast<long>(std::sqrt(2 * target));
    if (n * (n + 1) / 2 < target)
    {
        ++n;
    }
    assert(n * (n - 1) / 2 < target);
    assert(n * (n + 1) / 2 >= target);
    return (n - 1 + n * (n + 1) / 2 - target);
}

constexpr auto charAt(std::string_view orig, long dst)
{
    if (dst < std::ssize(orig))
    {
        return orig[dst];
    }
    return charAt(orig, cameFrom(std::ssize(orig), dst));
}

} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    constexpr auto P2Offset = 100'000'000'000'000;
    auto sol = Solution{};
    auto lines = readAllLines(input);
    auto seed = ctre::match<R"(Seed: (\w+))">(lines[0]).get<1>().to_string();
    auto start = ctre::match<R"(Password start: (\d+))">(lines[1]).get<1>().to_number() - 1;
    auto len = ctre::match<R"(Password length: (\d+))">(lines[2]).get<1>().to_number();

    for (auto i : std::views::iota(start, start + len))
    {
        sol.part1.push_back(charAt(seed, i));
    }
    for (auto i : std::views::iota(P2Offset + start, P2Offset + start + len))
    {
        sol.part2.push_back(charAt(seed, i));
    }
    return sol;
}
} // namespace aoc
