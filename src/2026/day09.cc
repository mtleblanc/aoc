#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <bitset>
#include <cassert>
#include <ranges>
#include <set>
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

constexpr auto charFromTrace(Trace t)
{

    using enum Trace;
    switch (t)
    {
    case Ul:
        return 'J';
    case Ud:
        return '|';
    case Ur:
        return 'L';
    case Ld:
        return '7';
    case Lr:
        return '-';
    case Dr:
        return 'F';
    case Obstruction:
        return '#';
    case Unknown:
        return '.';
    }
    std::unreachable();
}

constexpr auto dirsFrom(Trace t) -> std::vector<std::pair<int, int>>
{
    using enum Trace;
    switch (t)
    {
    case Ul:
        return {{-1, 0}, {0, -1}};
    case Ud:
        return {{-1, 0}, {1, 0}};
    case Ur:
        return {{-1, 0}, {0, 1}};
    case Ld:
        return {{0, -1}, {1, 0}};
    case Lr:
        return {{0, -1}, {0, 1}};
    case Dr:
        return {{1, 0}, {0, 1}};
    case Obstruction:
    case Unknown:
        return {};
    }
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
            // a bit annoying, but it's convenient to have a bit for Obstruction for the update
            // neighbors function, but we don't want it set
            possibilities = {(1UL << N) - 1};
            possibilities.reset(static_cast<unsigned long>(Trace::Obstruction));
            return;
        }
        possibilities.set(static_cast<size_t>(trace));
    }
};

constexpr auto coordsFor(long h, long w)
{
    return std::views::cartesian_product(std::views::iota(0, h), std::views::iota(0, w));
}

auto parseGrid(const std::vector<std::string>& input)
{
    return input |
           std::views::transform(
               [](const auto& line)
               {
                   return line | std::views::transform([](auto c) { return GridLocation{c}; }) |
                          toVec;
               }) |
           toVec;
}

constexpr auto countObstructions(const std::vector<std::vector<GridLocation>>& grid)
{
    return std::ranges::count_if(grid | std::views::join,
                                 [](const auto& gl) { return gl.trace == Trace::Obstruction; });
}

struct Grid
{
    std::vector<std::vector<GridLocation>> grid;
    long h;
    long w;
    decltype(coordsFor(0, 0)) coords;
    long obstrucitonCount;

    Grid(const std::vector<std::string>& input)
        : grid{parseGrid(input)}, h{std::ssize(grid)}, w{std::ssize(grid.front())},
          coords{coordsFor(h, w)}, obstrucitonCount{countObstructions(grid)}
    {
    }

    // auto print()
    // {
    //     for (const auto& row : grid)
    //     {
    //         std::println("{}", row |
    //                                std::views::transform([](const auto& cell)
    //                                                      { return charFromTrace(cell.trace); }) |
    //                                std::ranges::to<std::string>());
    //     }
    // }

    auto updateNeighbors(long y, long x)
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

    auto initialPrune()
    {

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
    }

    auto fillForced(bool checkValidity = false)
    {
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
                    if (checkValidity && !isValidAt(y, x))
                    {
                        return false;
                    }
                    updateNeighbors(y, x);
                    updated = true;
                }
            }
        }
        return true;
    }

    auto totalCost()
    {
        return std::ranges::fold_left(coords | std::views::transform(
                                                   [&](auto yx)
                                                   {
                                                       auto [y, x] = yx;
                                                       return cost(x, y, grid[y][x].trace);
                                                   }),
                                      0L, plus);
    }

    auto isValidAt(long y, long x) -> bool
    {
        using enum Trace;
        auto& cur = grid[y][x];
        if (cur.trace == Unknown || cur.trace == Obstruction)
        {
            return true;
        }
        auto step = dirsFrom(cur.trace).front();
        auto cy = y + step.first;
        auto cx = x + step.second;
        auto seen = std::set<std::pair<int, int>>{};
        seen.insert(std::make_pair(y, x));
        while (!seen.contains(std::make_pair(cy, cx)))
        {
            seen.insert(std::make_pair(cy, cx));
            if (grid[cy][cx].trace == Trace::Unknown)
            {
                return true;
            }
            auto nextDirs = dirsFrom(grid[cy][cx].trace);
            assert(nextDirs.size() == 2);
            if (nextDirs.back() == -1 * step)
            {
                nextDirs.pop_back();
            }
            step = nextDirs.back();

            cy += step.first;
            cx += step.second;
        }
        return std::ranges::all_of(coords,
                                   [&](const auto& coords)
                                   {
                                       auto [y, x] = coords;
                                       return seen.contains(coords) ||
                                              grid[y][x].trace == Trace::Obstruction;
                                   });
    }

    auto fillSpeculative()
    {
        auto unknownCoords = coords | std::views::filter(
                                          [&](auto yx)
                                          {
                                              auto [y, x] = yx;
                                              return grid[y][x].trace == Trace::Unknown;
                                          });
        auto it = unknownCoords.begin();
        if (it == unknownCoords.end())
        {
            return true;
        }
        auto [y, x] = *it;
        auto& cell = grid[y][x];
        if (cell.possibilities.count() == 0)
        {
            return false;
        }
        if (cell.possibilities.count() == 1)
        {
            throw std::logic_error{"speculative called with forced entries remaining"};
        }
        for (uint8_t i = 0; i < N - 1; ++i)
        {
            if (cell.possibilities.test(i))
            {
                grid[y][x].trace = static_cast<Trace>(i);
                if (!isValidAt(y, x))
                {
                    continue;
                }
                auto copy = *this;
                copy.updateNeighbors(y, x);
                if (!copy.fillForced(true))
                {
                    continue;
                }
                if (copy.fillSpeculative())
                {
                    *this = std::move(copy);
                    assert(std::ranges::none_of(grid | std::views::join, [](auto& cell)
                                                { return cell.trace == Trace::Unknown; }));
                    return true;
                }
            }
        }
        return false;
    }
};

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto grid = Grid(readAllLines(input));
    grid.initialPrune();
    grid.fillForced();
    auto part1 = grid.totalCost();
    [[maybe_unused]] auto res = grid.fillSpeculative();
    assert(res);
    return {part1, grid.totalCost()};
}
} // namespace aoc
