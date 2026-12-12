#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <iterator>
#include <ranges>
#include <utility>
#include <vector>

/* https://adventofcode.com/2026/day/10
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 10;
using Solution = Solution_t<YEAR, DAY>;

namespace vw = std::views;
namespace rg = std::ranges;

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    Solution sol{};
    auto maze = readAllLines(input);
    auto locations =
        vw::enumerate(maze) |
        vw::transform(
            [](auto indexedRow)
            {
                auto [y, row] = indexedRow;
                return vw::enumerate(row) | vw::transform(
                                                [=](auto indexedCell)
                                                {
                                                    auto [x, c] = indexedCell;
                                                    return std::make_tuple(std::make_pair(y, x), c);
                                                });
            }) |
        vw::join;

    auto robots = locations |
                  vw::filter(
                      [](auto loc)
                      {
                          auto [coords, c] = loc;
                          return c == '@';
                      }) |
                  toVec;
    auto mazeSeparators = maze | vw::enumerate |
                          vw::filter(
                              [](auto indexedRow)
                              {
                                  auto [y, row] = indexedRow;
                                  return row.size() == 0;
                              }) |
                          vw::keys | toVec;

    auto counts = std::vector<long>{};
    counts.resize(mazeSeparators.size() + 1UZ);

    // Puzzle contains text that says 2 robots cannot occupy the same location, but the input data
    // shows all robots are isolated from each other.  So we can just look at each robot in serial.
    // Each maze also has a wall all the way around, so no bounds checking is required
    for (auto [coords, c] : robots)
    {
        auto dist = 0;
        auto frontier = std::vector{coords};
        auto nextFrontier = decltype(frontier){};
        while (!frontier.empty())
        {
            ++dist;
            for (auto [y, x] : frontier)
            {
                for (auto [dy, dx] : DIRS4)
                {
                    auto& neighbour = maze[y + dy][x + dx];
                    if (neighbour == 'S')
                    {
                        goto found;
                    }
                    if (neighbour == '.')
                    {
                        neighbour = 'F';
                        nextFrontier.emplace_back(y + dy, x + dx);
                    }
                }
            }
            std::swap(frontier, nextFrontier);
            nextFrontier.clear();
        }
    found:
        auto mazeIndex =
            rg::distance(mazeSeparators.begin(),
                         rg::find_if(mazeSeparators, [&](auto row) { return row > coords.first; }));
        counts[mazeIndex] += dist;
    }
    sol.part1 = rg::fold_left(counts, 1L, times);

    return sol;
}
} // namespace aoc
