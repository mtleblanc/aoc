#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <bitset>
#include <cassert>
#include <ranges>
#include <utility>

/* https://adventofcode.com/2026/day/9
 */
namespace aoc
{
constexpr size_t Y = 2026;
constexpr size_t D = 9;
using Solution = Solution_t<Y, D>;

namespace
{
using std::size_t;

enum class Trace : uint8_t
{
    Ul,
    Ud,
    Ur,
    Ld,
    Lr,
    Dr,
    Obstruction,
    Unknown,
};

constexpr auto traceFromChar(char c)
{
    using enum Trace;
    switch (c)
    {
    case 'J':
        return Ul;
    case '|':
        return Ud;
    case 'L':
        return Ur;
    case '7':
        return Ld;
    case '-':
        return Lr;
    case 'F':
        return Dr;
    case '#':
        return Obstruction;
    case '.':
        return Unknown;
    default:
        std::unreachable();
    }
}

constexpr auto N = static_cast<size_t>(Trace::Unknown);
constexpr size_t bitFor(Trace t)
{
    return 1UL << static_cast<size_t>(t);
}

template <typename... Traces>
    requires(std::same_as<Trace, Traces> && ...)
constexpr size_t bitsFor(Traces... ts)
{
    return (bitFor(ts) | ...);
}

constexpr Trace traceFor(unsigned long bit)
{
    return static_cast<Trace>(std::countr_zero(bit));
}

constexpr std::bitset<N> GoesUp{bitsFor(Trace::Ul, Trace::Ud, Trace::Ur)};
constexpr std::bitset<N> GoesLeft{bitsFor(Trace::Ul, Trace::Ld, Trace::Lr)};
constexpr std::bitset<N> GoesDown{bitsFor(Trace::Ud, Trace::Ld, Trace::Dr)};
constexpr std::bitset<N> GoesRight{bitsFor(Trace::Ur, Trace::Lr, Trace::Dr)};

constexpr auto cost(int x, int y, Trace t) -> long
{
    // NOLINTBEGIN
    auto factor = 1 + x * 1000 + y;
    using enum Trace;
    switch (t)
    {
    case Ud:
        return factor * 2;
    case Lr:
        return factor * 3;
    case Dr:
        return factor * 5;
    case Ld:
        return factor * 7;
    case Ur:
        return factor * 11;
    case Ul:
        return factor * 13;
    case Obstruction:
    case Unknown:
        return 0;
    }
    // NOLINTEND
    std::unreachable();
}

struct GridLocation
{
    Trace trace;
    std::bitset<N> possibilities;

    GridLocation(char c) : trace(traceFromChar(c))
    {
        if (trace == Trace::Obstruction)
        {
            return;
        }
        if (trace == Trace::Unknown)
        {
            possibilities = {(1UL << (N - 1)) - 1};
            return;
        }
        possibilities.set(static_cast<size_t>(trace));
    }
};

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto grid =
        readAllLines(input) |
        std::views::transform(
            [](const auto& line)
            {
                return line | std::views::transform([](auto c) { return GridLocation{c}; }) | toVec;
            }) |
        toVec;
    const auto h = std::ssize(grid);
    const auto w = std::ssize(grid.front());

    const auto coords =
        std::views::cartesian_product(std::views::iota(0, h), std::views::iota(0, w));

    const auto updateNeighbors = [&](auto y, auto x)
    {
        using enum Trace;
        const auto& cell = grid[y][x];
        if (cell.trace == Unknown)
        {
            return;
        }
        const auto pos = static_cast<unsigned long>(cell.trace);
        if (x > 0)
        {
            grid[y][x - 1].possibilities &= GoesLeft.test(pos) ? GoesRight : ~GoesRight;
        }
        if (x < w - 1)
        {
            grid[y][x + 1].possibilities &= GoesRight.test(pos) ? GoesLeft : ~GoesLeft;
        }
        if (y > 0)
        {
            grid[y - 1][x].possibilities &= GoesUp.test(pos) ? GoesDown : ~GoesDown;
        }
        if (y < h - 1)
        {
            grid[y + 1][x].possibilities &= GoesDown.test(pos) ? GoesUp : ~GoesUp;
        }
    };

    for (auto& row : grid)
    {
        row.front().possibilities &= ~GoesLeft;
        row.back().possibilities &= ~GoesRight;
    }

    for (auto& v : grid.front())
    {
        v.possibilities &= ~GoesUp;
    }

    for (auto& v : grid.back())
    {
        v.possibilities &= ~GoesDown;
    }

    for (auto [y, x] : coords)
    {
        updateNeighbors(y, x);
    }

    auto updated = true;
    while (updated)
    {
        updated = false;
        for (auto [y, x] : coords)
        {
            auto& cell = grid[y][x];
            if (cell.trace == Trace::Unknown && cell.possibilities.count() == 1)
            {
                cell.trace = traceFor(cell.possibilities.to_ulong());
                updateNeighbors(y, x);
                updated = true;
            }
        }
    }

    for (auto [y, x] : coords)
    {
        auto& cell = grid[y][x];
        if (cell.trace != Trace::Unknown && cell.trace != Trace::Obstruction)
        {
            assert(cell.possibilities.count() == 1);
            assert(traceFor(cell.possibilities.to_ulong()) == cell.trace);
        }
    }

    auto part1 = std::ranges::fold_left(
        std::views::cartesian_product(std::views::iota(0, h), std::views::iota(0, w)) |
            std::views::transform(
                [&](auto yx)
                {
                    auto [y, x] = yx;
                    return cost(x, y, grid[y][x].trace);
                }),
        0, plus);
    return {part1};
}
} // namespace aoc
