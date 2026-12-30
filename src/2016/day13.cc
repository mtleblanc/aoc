#include "aoc.hh"
#include "coords.hh"
#include "graph.hh"
#include "map.hh"
#include "util.hh"
#include <stdexcept>

/* https://adventofcode.com/2016/day/13
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 13;
using Solution = Solution_t<Y, D>;

namespace
{
using Coord = std::pair<int, int>;

constexpr auto neighbours(int seed)
{
    auto valid = [=](Coord c)
    {
        auto [x, y] = c;
        return x >= 0 && y >= 0 &&
               std::popcount(static_cast<uint32_t>(x * x + 3 * x + 2 * x * y + y + y * y + seed)) % 2 == 0;
    };
    return [=](Coord c) { return DIRS4 | vw::transform([=](auto d) { return c + d; }) | vw::filter(valid); };
}

auto part1(int seed)
{
    constexpr auto Target = std::make_pair(31, 39);
    auto bfs = search(Coord{1, 1}, neighbours(seed));
    auto it = rg::find(bfs, Target, project<1>);
    if (it == bfs.end())
    {
        throw std::invalid_argument{"No solution found"};
    }
    return (*it).first;
}

auto part2(int seed)
{
    constexpr auto MaxSteps = 50;
    auto bfs = search(Coord{1, 1}, neighbours(seed));
    auto locations = bfs | vw::take_while([](const auto& p) { return p.first <= MaxSteps; });
    return rg::distance(locations);
}

} // namespace
template <> Solution solve<Y, D>(std::istream& input)
{
    int seed{};
    input >> seed;

    return {part1(seed), part2(seed)};
}
} // namespace aoc
