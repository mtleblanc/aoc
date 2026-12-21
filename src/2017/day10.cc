#include "aoc.hh"
#include "knothash.hh"
#include "util.hh"
#include <ranges>

/* https://adventofcode.com/2017/day/10
 */
namespace aoc
{
constexpr size_t Y = 2017;
constexpr size_t D = 10;

template <> struct SolutionType<Y, D>
{
    using type = StringSolution;
};
using Solution = Solution_t<Y, D>;

namespace
{
int part1(std::string_view text)
{
    auto part1Lengths = readNumbers(text);
    auto part1Hash = hash(part1Lengths);
    return part1Hash[0] * part1Hash[1];
}

std::string part2(std::string_view text)
{
    auto lengths = std::ranges::to<std::vector>(
        trim(text) | std::views::transform([](auto c) -> int { return c; }));
    auto dense = denseHash(lengths) | std::views::transform([](auto n) { return toHex(n, 2); });
    return std::ranges::fold_left(dense, std::string{}, std::plus<>());
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto text = slurp(input);
    return {std::to_string(part1(text)), part2(text)};
}
} // namespace aoc
