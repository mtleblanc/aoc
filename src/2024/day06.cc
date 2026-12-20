#include "aoc.hh"
#include "coords.hh"
#include "grid.hh"

/* https://adventofcode.com/2024/day/6
 */
namespace aoc
{
constexpr size_t YEAR = 2024;
constexpr size_t DAY = 6;

namespace
{
using Coord = std::pair<int, int>;
using States = std::vector<uint8_t>;

auto step(const Grid& grid, Coord loc, Coord dir)
{
    auto ahead = loc + dir;
    if (grid.isInBounds(ahead) && grid[ahead] == '#')
    {
        // turn
        return std::make_tuple(loc, Coord(dir.second, -dir.first));
    }
    return std::make_tuple(ahead, dir);
}

auto runUntilLoopOrExit(const Grid& grid, Coord pos, Coord dir, States& states)
{
    auto w = grid.width();
    auto set = [&](auto pos, auto bit) { states[w * pos.first + pos.second] |= bit; };
    auto test = [&](auto pos, auto bit) { return states[w * pos.first + pos.second] & bit; };
    auto dirBit = [](auto dir) { return 1 << ((dir.first + 1) * 2 + (dir.second + 1)); };

    while (grid.isInBounds(pos))
    {
        if (test(pos, dirBit(dir)))
        {
            return true;
        }
        set(pos, dirBit(dir));
        auto [nextPos, nextDir] = step(grid, pos, dir);
        pos = nextPos;
        dir = nextDir;
    }
    return false;
}
} // namespace

template <> Solution_t<YEAR, DAY> solve<YEAR, DAY>(std::istream& input)
{
    auto sol = Solution_t<YEAR, DAY>{};
    auto grid = Grid{readAllLines(input)};
    if (grid.empty())
    {
        throw std::invalid_argument{"Empty grid"};
    }

    const auto it = grid.coordOf('^');
    if (!it)
    {
        throw std::invalid_argument{"No guard found"};
    }

    const auto guard = *it;
    const auto dir = std::make_pair(-1, 0);

    auto part1States = States(grid.size());
    if (runUntilLoopOrExit(grid, guard, dir, part1States))
    {
        throw std::invalid_argument{"Guard loops"};
    }

    auto part2States = States(grid.size());
    for (auto [index, state] : part1States | vw::enumerate)
    {
        if (state == 0)
        {
            continue;
        }
        ++sol.part1;
        const auto pos = grid.coord(index);
        if (pos == guard)
        {
            continue;
        }
        assert(grid[pos] == '.');
        grid[pos] = '#';
        if (runUntilLoopOrExit(grid, guard, dir, part2States))
        {
            ++sol.part2;
        }
        rg::fill(part2States, 0);
        grid[pos] = '.';
    }

    return sol;
}
} // namespace aoc
