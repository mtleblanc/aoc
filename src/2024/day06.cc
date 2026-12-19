#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <functional>
#include <set>

/* https://adventofcode.com/2024/day/6
 */
namespace aoc
{
constexpr size_t YEAR = 2024;
constexpr size_t DAY = 6;

namespace
{
auto isRectangular(const auto& r)
{
    auto sizes = r | vw::transform(rg::size);
    return rg::adjacent_find(sizes, rg::not_equal_to{}) == sizes.end();
}

[[maybe_unused]] auto enumerate2d(const auto& r)
{
    return r | vw::enumerate |
           vw::transform(
               [](auto p)
               {
                   auto [y, row] = p;
                   return row | vw::enumerate |
                          vw::transform(
                              [=](auto q)
                              {
                                  auto [x, ref] = q;
                                  return std::tuple<decltype(std::make_pair(x, y)),
                                                    decltype(std::get<1>(q))>{std::make_pair(y, x),
                                                                              ref};
                              });
               }) |
           vw::join;
}
} // namespace

template <> Solution_t<YEAR, DAY> solve<YEAR, DAY>(std::istream& input)
{
    auto sol = Solution_t<YEAR, DAY>{};
    auto grid = readAllLines(input);
    assert(grid.size() > 0 && isRectangular(grid));
    auto h = isize(grid);
    auto w = isize(grid.front());

    auto withCoords = enumerate2d(grid);
    auto it = rg::find(withCoords, '^', [](auto c) { return std::get<1>(c); });
    if (it == withCoords.end())
    {
        throw std::invalid_argument{"No guard found"};
    }
    auto [pos, val] = *it;
    auto [y, x] = pos;
    auto guard = std::make_pair(narrow(y), narrow(x));
    auto seen = std::set{guard};
    auto dir = std::make_pair(-1, 0);
    auto isInBounds = [=](auto p)
    {
        auto [y, x] = p;
        return y >= 0 && y < h && x >= 0 && x < w;
    };

    auto curPos = guard;
    while (isInBounds(curPos))
    {
        seen.insert(curPos);
        auto nextPos = curPos + dir;
        if (isInBounds(nextPos) && grid[nextPos.first][nextPos.second] == '#')
        {
            dir = std::make_pair(dir.second, -dir.first);
        }
        else
        {
            curPos = nextPos;
        }
    }
    sol.part1 = isize(seen);

    for (auto pos : seen)
    {
        if (pos == guard)
        {
            continue;
        }
        auto seenWithDirections = std::set{std::make_tuple(pos, dir)};
        assert(grid[pos.first][pos.second] == '.');
        grid[pos.first][pos.second] = '#';
        dir = std::make_pair(-1, 0);
        curPos = guard;
        while (isInBounds(curPos))
        {
            auto cur = std::make_tuple(curPos, dir);
            if (seenWithDirections.contains(cur))
            {
                ++sol.part2;
                break;
            }
            seenWithDirections.insert(cur);
            auto nextPos = curPos + dir;
            if (isInBounds(nextPos) && grid[nextPos.first][nextPos.second] == '#')
            {
                dir = std::make_pair(dir.second, -dir.first);
            }
            else
            {
                curPos = nextPos;
            }
        }
        grid[pos.first][pos.second] = '.';
    }

    return sol;
}
} // namespace aoc
