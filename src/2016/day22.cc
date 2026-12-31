#include "aoc.hh"
#include "coords.hh"
#include "graph.hh"
#include "map.hh"
#include <algorithm>
#include <cassert>
#include <ctre.hpp>
#include <ranges>
#include <stdexcept>
#include <utility>

/* https://adventofcode.com/2016/day/22
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 22;
using Solution = Solution_t<Y, D>;

namespace
{
struct Node
{
    int x;
    int y;
    int cap;
    int used;

    [[nodiscard]] constexpr auto coords() const
    {
        return std::make_pair(x, y);
    }

    constexpr auto operator<=>(const Node& o) const = default;
};

[[maybe_unused]] std::istream& operator>>(std::istream& is, Node& n)
{
    constexpr auto DF = ctll::fixed_string(R"(/dev/grid/node-x(\d+)-y(\d+)\s*(\d+)T\s*(\d+)T\s*(\d+)T\s*(\d+)%)");
    constexpr auto X = 1;
    constexpr auto Y = 2;
    constexpr auto Capacity = 3;
    constexpr auto Used = 4;
    std::string line;
    std::getline(is, line);
    if (auto m = ctre::match<DF>(line))
    {
        n.x = m.get<X>().to_number();
        n.y = m.get<Y>().to_number();
        n.cap = m.get<Capacity>().to_number();
        n.used = m.get<Used>().to_number();
        return is;
    }
    is.setstate(std::ios_base::failbit);
    return is;
}

auto canMove(const Node& from)
{
    return [&from](const Node& to) { return from != to && from.used > 0 && to.cap - to.used >= from.used; };
}

auto countValid(const std::vector<Node>& nodes)
{
    return rg::fold_left(nodes | vw::transform([&](auto n) { return rg::count_if(nodes, canMove(n)); }), 0, plus);
}

// It doesn't seem viable to solve this problem in general, but the input is very constrained
//  * One node is empty and is the only node that has space for any other node's data
//  * A handful of nodes are large and nearly full and no node has free space to take their data
//  * The remaining nodes fit into empty, and after moving their data, they become the empty node
//  with the above two properties still holding
//
// So this is just a sliding block puzzle with some blocks fixed.  I imagine the shortest solution
// for a full ~1000 block puzzle is also infeasible, but to just solve one piece we can just do a
// bfs or A*

constexpr auto abs(std::pair<int, int> p)
{
    return std::make_pair(std::abs(p.first), std::abs(p.second));
}

constexpr auto magnitude(std::pair<int, int> p)
{
    return p.first + p.second;
}

struct State
{
    std::pair<int, int> empty;
    std::pair<int, int> target;

    constexpr State() = default;
    constexpr State(std::pair<int, int> empty, std::pair<int, int> target) : empty{empty}, target{target} {}
    constexpr auto operator<=>(const State& o) const = default;

    [[nodiscard]] constexpr auto isDone() const
    {
        return target == std::pair(0, 0);
    }

    [[nodiscard]] constexpr auto h() const
    {
        if (isDone())
        {
            return 0;
        }
        return 3 * (magnitude(target) - 1) + magnitude(abs(empty - target));
    }

    [[nodiscard]] constexpr State move(std::pair<int, int> dir) const
    {
        State ret{empty + dir, target};
        if (ret.empty == target)
        {
            ret.target = empty;
        }
        return ret;
    }
};

auto solveSlidingBlock(const std::vector<Node>& nodes)
{
    auto empty = rg::find_if(nodes, [](auto n) { return n.used == 0; });
    auto space = empty->cap;

    auto target = rg::max(nodes | vw::filter([](auto n) { return n.y == 0; }) | vw::transform(&Node::x));
    auto startState = State{empty->coords(), {target, 0}};

    // padding so we can skip bounds checking
    auto width = rg::max(nodes | vw::transform(&Node::x)) + 2;
    auto height = rg::max(nodes | vw::transform(&Node::y)) + 3;
    auto validIndices = std::vector<uint8_t>(static_cast<size_t>(width) * height);
    auto valid = [&](std::pair<int, int> p) -> auto&
    {
        auto [x, y] = p;
        return validIndices[width + x + y * width];
    };

    for (const auto& n : nodes | vw::filter([=](const auto& n) { return n.used <= space; }))
    {
        valid(n.coords()) = 1;
    }

    auto neighbours = [&](const State& state)
    {
        return DIRS4 | vw::filter([&](auto d) { return valid(d + state.empty); }) |
               vw::transform([&](auto d) { return state.move(d); });
    };

    auto astar = search(startState, neighbours, [](const State& state) { return state.h(); });
    auto it = rg::find_if(astar, [](const State& state) { return state.isDone(); }, project<1>);
    if (it == astar.end())
    {
        throw std::invalid_argument{"No solution found"};
    }
    return (*it).first;
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    std::string tmp;
    // 2 header lines
    std::getline(input, tmp);
    std::getline(input, tmp);
    auto nodes = readAll<Node>(input);
    assert(input.eof());
    return {static_cast<int>(countValid(nodes)), solveSlidingBlock(nodes)};
}
} // namespace aoc
