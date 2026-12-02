#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <functional>
#include <ranges>

/* https://adventofcode.com/2026/day/1
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 1;
using Solution = Solution_t<YEAR, DAY>;

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    using namespace std::views;
    auto data = readAll<int>(input);
    std::ranges::sort(data);
    auto sizes = data | chunk_by(eq) |
                 transform([](auto r) { return std::make_pair(r.size(), r.front()); }) | toVec;
    std::ranges::sort(sizes);
    auto ordered = sizes | values;
    auto part1 = std::ranges::fold_left(ordered | reverse | take(3), 1, times);
    auto part2 = std::ranges::fold_left(ordered | take(3), 1, times);

    return {part1, part2};
}
} // namespace aoc
