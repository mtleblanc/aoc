#include "aoc.hh"
#include "graph.hh"
#include "grid.hh"

/* https://adventofcode.com/2024/day/10
 */
namespace aoc
{
constexpr size_t YEAR = 2024;
constexpr size_t DAY = 10;
using Solution = Solution_t<YEAR, DAY>;

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    constexpr auto PathLength = 9;
    const auto grid = Grid{readAllLines(input), '#'};
    const auto dirs = std::array{-1, 1, -grid.width(), grid.width()};

    auto counts = std::vector<int>(grid.size());
    auto neighbours = [&](auto index)
    {
        return dirs | vw::filter([=, &grid](auto d) { return grid[index + d] == grid[index] + 1; }) |
               vw::transform([=](auto d) { return index + d; });
    };

    auto sol = Solution{};
    for (auto start : findAllIndices(grid, '0'))
    {
        counts[start] = 1;
        // TODO: Currently this is actually Dijkstra which uses an unneeded heap and distance map, but it's more than
        // fast enough.  We should make a straight BFS version though as that's useful in many problems.
        auto bfs = searchRange(start, neighbours);
        for (auto [dist, index] : bfs)
        {
            if (dist < PathLength)
            {
                for (auto n : neighbours(index))
                {
                    counts[n] += counts[index];
                }
            }
            else
            {
                ++sol.part1;
                sol.part2 += counts[index];
            }
        }
        rg::fill(counts, 0);
    }
    return sol;
}
} // namespace aoc
