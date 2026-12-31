#include "aoc.hh"
#include "graph.hh"
#include "grid.hh"
#include "map.hh"
#include <algorithm>
#include <cassert>
#include <ranges>

/* https://adventofcode.com/2016/day/24
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 24;
using Solution = Solution_t<Y, D>;

namespace
{

struct State : BytesHashable
{
    int index{};
    unsigned remaining{};

    constexpr State() = default;
    constexpr State(int index, unsigned remaining) : index{index}, remaining{remaining} {}

    constexpr bool operator==(const State&) const = default;
};

auto toBit(char c) -> unsigned
{
    assert(c >= '0' && c <= '9');
    return 1U << (c - '0');
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    const auto lines = readAllLines(input);
    const auto grid = Grid{lines, '#'};

    auto start = State{*grid.indexOf('0'), 0U};

    auto targets = grid | vw::filter([](auto c) { return c != '#' && c != '.' && c != '0'; });
    start.remaining = rg::fold_left(targets, 0U, [=](auto acc, auto c) { return acc | toBit(c); });

    auto clearBitAt = [&](auto index, auto remaining)
    {
        auto c = grid[index];
        return c == '.' ? remaining : remaining & ~toBit(c);
    };

    auto end = State{start.index, 0U};

    auto directions = std::array{-1, 1, -grid.width(), grid.width()};
    auto neighbours = [&](const State& state)
    {
        auto [index, remaining] = state;
        return directions | vw::transform([=](auto dir) { return index + dir; }) |
               vw::filter([&](auto i) { return grid[i] != '#'; }) |
               vw::transform([=, &clearBitAt](auto i) { return State{i, clearBitAt(i, remaining)}; });
    };

    auto bfs = search<State, int, OpenAddressHashMap<State, int>>(start, neighbours);
    Solution sol;
    auto it = rg::find_if(bfs, [](auto state) { return state.remaining == 0; }, project<1>);
    if (it == bfs.end())
    {
        throw std::invalid_argument{"No solution found"};
    }
    sol.part1 = (*it).first;
    it = rg::find_if(std::move(it), bfs.end(), [=](auto state) { return state == end; }, project<1>);
    if (it == bfs.end())
    {
        throw std::invalid_argument{"No solution found"};
    }
    sol.part2 = (*it).first;
    return sol;
}
} // namespace aoc
