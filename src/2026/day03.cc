#include "aoc.hh"
#include "coords.hh"
#include <cassert>
#include <set>

/* https://adventofcode.com/2026/day/3
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 3;
using Solution = Solution_t<YEAR, DAY>;

namespace
{
auto coordSet(const auto& data)
{
    auto trees = std::vector<std::pair<int, int>>{};
    for (auto [y, row] : std::views::enumerate(data))
    {
        for (auto [x, c] : std::views::enumerate(row))
        {
            if (c == '#')
            {
                trees.emplace_back(y, x);
            }
        }
    }
    return trees;
}
} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    auto data = readAllLines(input);
    auto rows = std::ssize(data);
    auto cols = std::ssize(data.front());
    auto hasTree = [&](auto c)
    {
        auto [y, x] = c;
        return y >= 0 && y < rows && x >= 0 && x < cols && data[y][x] == '#';
    };
    auto trees = coordSet(data);
    auto sol = Solution{};
    for (auto it1 = trees.begin(); it1 != trees.end(); ++it1)
    {
        for (auto it2 = std::next(it1); it2 != trees.end(); ++it2)
        {
            auto c1 = *it1;
            auto c2 = *it2;
            auto [dy, dx] = c2 - c1;
            auto ortho = std::make_pair(dx, -dy);
            // only count when c1 is the smallest corner.  c2 is larger since it2 > it1 by
            // construction.  c3 will be larger if both c2 and c4 are, so it suffices to check if c1
            // < c4.  dy >= 0 again due to iterator order, so c4 = c1 + [dx, -dy] will be greater
            // than c1 exactly when dx > 0
            if (dx <= 0)
            {
                continue;
            }
            auto c3 = c2 + ortho;
            auto c4 = c1 + ortho;
            if (hasTree(c3) && hasTree(c4))
            {
                ++sol.part2;
                if (dy == 0)
                {
                    ++sol.part1;
                }
            }
        }
    }
    return sol;
}
} // namespace aoc
