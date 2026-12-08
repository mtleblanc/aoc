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
constexpr auto indices(long off, long n, long i)
{
    auto src = n - 1 + i;
    auto dst = off + n * (n + 1) / 2 - i - 1;
    return std::make_pair(src, dst);
}

constexpr auto cameFrom(long off, long dst)
{
    auto addedChars = dst - off + 1;
    auto n = static_cast<long>(std::sqrt(2 * addedChars));
    while (n * (n + 1) / 2 < addedChars)
    {
        ++n;
    }
    while (n * (n + 1) / 2 - addedChars > n)
    {
        --n;
    }
    return std::make_pair(n, n * (n + 1) / 2 - addedChars);
}

constexpr auto charAt(std::string_view orig, long dst)
{
    if (dst < std::ssize(orig))
    {
        return orig[dst];
    }
    auto [n, i] = cameFrom(std::ssize(orig), dst);
    return charAt(orig, n - 1 + i);
}

} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    constexpr auto part2Offset = 100'000'000'000'000;
    auto sol = Solution{};
    auto lines = readAllLines(input);
    auto seed = ctre::match<R"(Seed: (\w+))">(lines[0]).get<1>().to_string();
    auto start = ctre::match<R"(Password start: (\d+))">(lines[1]).get<1>().to_number();
    auto len = ctre::match<R"(Password length: (\d+))">(lines[2]).get<1>().to_number();
    // auto seed = std::string{"abcde"};
    // auto len = 8;
    // auto start = 60;

    auto password = seed;
    for (auto n = 1; std::ssize(password) < start + len; ++n)
    {
        password.append_range(password | std::views::drop(n - 1) | std::views::take(n) |
                              std::views::reverse);
    }
    bool done = false;
    for (auto n = 1; !done; ++n)
    {
        for (auto i = 0; i < n; ++i)
        {
            auto [src, dst] = indices(std::ssize(seed), n, i);
            if (dst >= std::ssize(password))
            {
                done = true;
                break;
            }
            assert(password[src] == password[dst]);
            [[maybe_unused]] auto [nn, ii] = cameFrom(std::ssize(seed), dst);
            assert(nn == n && ii == i);
        }
    }
    for (auto i = 0; i < std::ssize(password); ++i)
    {
        assert(charAt(password, i) == password[i]);
    }

    sol.part1 = password.substr(start - 1, len);
    for (auto i : std::views::iota(part2Offset + start - 1, part2Offset + start + len - 1))
    {
        sol.part2.push_back(charAt(seed, i));
    }
    return sol;
}
} // namespace aoc
