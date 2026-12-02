#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <stdexcept>

/* https://adventofcode.com/2026/day/2
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 2;
using Solution = Solution_t<YEAR, DAY>;

namespace
{
inline constexpr auto ORDER = std::string_view{"roygbv"};
inline constexpr auto N = static_cast<int>(ORDER.size());
constexpr auto index(char c)
{
    auto ret = ORDER.find(c);
    if (ret == std::string::npos)
    {
        throw std::invalid_argument{"Unrecognized color"};
    }
    // return N instead of 0 so part 2 can just sort decending
    return static_cast<int>(ret == 0 ? N : ret);
}

auto distance(const auto& instructions)
{
    auto cur = N;
    auto dist = 0;
    for (auto next : instructions)
    {
        // same value -> move by N to next occurrence
        dist += mod(next - cur - 1, N) + 1;
        cur = next;
    }
    return dist;
}
} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    auto instructions = trim(slurp(input)) | std::views::transform(index) | toVec;
    auto part1 = distance(instructions);
    std::ranges::sort(instructions, gt);
    auto part2 = distance(instructions);
    return {part1, part2};
}
} // namespace aoc
