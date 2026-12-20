#include "aoc.hh"
#include "coords.hh"
#include "grid.hh"
#include <cassert>
#include <functional>
#include <map>
#include <numeric>

/* https://adventofcode.com/2024/day/8
 */
namespace aoc
{
constexpr size_t YEAR = 2024;
constexpr size_t DAY = 8;
using Solution = Solution_t<YEAR, DAY>;

namespace
{
using NodeList = std::vector<std::pair<int, int>>;
using Nodes = std::map<char, NodeList>;

auto reduce(std::pair<int, int> c)
{
    auto [y, x] = c;
    auto g = std::gcd(y, x);
    return std::make_pair(y / g, x / g);
}

auto pairs(const auto& r)
{
    return r | vw::enumerate |
           vw::transform(
               [&](auto indexed)
               {
                   auto [i, e1] = indexed;
                   return r | vw::drop(i + 1) |
                          vw::transform([=](auto e2) { return std::make_pair(e1, e2); });
               }) |
           vw::join;
}

template <size_t Part> auto countAntinodes(const Grid& grid, const Nodes& nodes)
{
    auto antinodes = std::vector<int>(grid.size());

    auto addIfInBounds = [&](auto c)
    {
        if (grid.isInBounds(c))
        {
            antinodes[grid.index(c)] = true;
            return true;
        }
        return false;
    };

    for (auto [n1, n2] : nodes | vw::values | vw::transform(pairs<NodeList>) | vw::join)
    {
        if constexpr (Part == 1)
        {
            auto diff = n1 - n2;
            addIfInBounds(n1 + diff);
            addIfInBounds(n2 - diff);
        }
        else
        {
            assert(n1 != n2);
            auto diff = reduce(n1 - n2);
            auto p = n2;
            while (addIfInBounds(p))
            {
                p += diff;
            }
            diff = -1 * diff;
            p = n2 + diff;
            while (addIfInBounds(p))
            {
                p += diff;
            }
        }
    }
    return rg::count_if(antinodes, std::identity{});
}

} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    const auto grid = Grid{readAllLines(input)};
    auto nodes = Nodes{};
    for (auto [pos, val] : grid.enumerateWithCoords())
    {
        if (val == '.')
        {
            continue;
        }
        nodes[val].push_back(pos);
    }

    return {countAntinodes<1>(grid, nodes), countAntinodes<2>(grid, nodes)};
}
} // namespace aoc
