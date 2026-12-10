#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <bitset>
#include <cassert>
#include <ranges>
#include <set>
#include <stdexcept>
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

constexpr auto dirsFrom(Trace t) -> std::array<std::pair<int, int>, 2>
{
    using enum Trace;
    switch (t)
    {
    case Ul:
        return {{{-1, 0}, {0, -1}}};
    case Ud:
        return {{{-1, 0}, {1, 0}}};
    case Ur:
        return {{{-1, 0}, {0, 1}}};
    case Ld:
        return {{{0, -1}, {1, 0}}};
    case Lr:
        return {{{0, -1}, {0, 1}}};
    case Dr:
        return {{{1, 0}, {0, 1}}};
    case Obstruction:
    case Unknown:
        return {};
    }
    std::unreachable();
}

struct Grid;

struct GridLocation
{
    Trace trace = Trace::Unknown;
    std::bitset<N> possibilities;
    std::pair<int, int> groupRep;
    std::pair<int, int> loc;

    GridLocation(char c)
    {
        auto t = traceFromChar(c);
        if (t == Trace::Obstruction)
        {
            trace = t;
            return;
        }
        if (t == Trace::Unknown)
        {
            // a bit annoying, but it's convenient to have a bit for Obstruction for the update
            // neighbors function, but we don't want it set
            possibilities = {(1UL << N) - 1};
            possibilities.reset(static_cast<unsigned long>(Trace::Obstruction));
            return;
        }
        possibilities.set(static_cast<size_t>(t));
    }

    bool setTrace(Grid& grid);
    std::pair<int, int> rep(Grid& grid);
    constexpr auto cost() -> long
    {
        auto [y, x] = loc;
        // NOLINTBEGIN
        auto factor = 1 + x * 1000 + y;
        using enum Trace;
        switch (trace)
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
           std::views::join | toVec;
}

struct Grid
{
    std::vector<GridLocation> grid;
    long h;
    long w;

    Grid(const std::vector<std::string>& input)
        : grid{parseGrid(input)}, h{std::ssize(input)}, w{std::ssize(input.front())}
    {
        for (auto yx : coordsFor(h, w))
        {
            operator[](yx).loc = yx;
            operator[](yx).groupRep = yx;
        }
    }

    auto left(const auto& cell) -> GridLocation&
    {
        return operator[](cell.loc + std::make_pair(0, -1));
    }
    auto right(const auto& cell) -> GridLocation&
    {
        return operator[](cell.loc + std::make_pair(0, 1));
    }
    auto up(const auto& cell) -> GridLocation&
    {
        return operator[](cell.loc + std::make_pair(-1, 0));
    }
    auto down(const auto& cell) -> GridLocation&
    {
        return operator[](cell.loc + std::make_pair(1, 0));
    }

    auto updateNeighbors(std::pair<int, int> loc) -> bool
    {
        using enum Trace;
        const auto& cell = operator[](loc);
        auto [y, x] = loc;
        if (cell.trace == Unknown)
        {
            throw std::logic_error{"Update neighbors called on unknown cell"};
        }
        const auto t = static_cast<unsigned long>(cell.trace);
        if (x > 0)
        {
            left(cell).possibilities &= GoesLeft.test(t) ? GoesRight : ~GoesRight;
            if (!left(cell).setTrace(*this))
            {
                return false;
            }
        }
        if (x < w - 1)
        {
            right(cell).possibilities &= GoesRight.test(t) ? GoesLeft : ~GoesLeft;
            if (!right(cell).setTrace(*this))
            {
                return false;
            }
        }
        if (y > 0)
        {
            up(cell).possibilities &= GoesUp.test(t) ? GoesDown : ~GoesDown;
            if (!up(cell).setTrace(*this))
            {
                return false;
            }
        }
        if (y < h - 1)
        {
            down(cell).possibilities &= GoesDown.test(t) ? GoesUp : ~GoesUp;
            if (!down(cell).setTrace(*this))
            {
                return false;
            }
        }
        return true;
    };

    auto initialPrune()
    {
        for (auto x = 0; x < w; ++x)
        {
            operator[]({0, x}).possibilities &= ~GoesUp;
            operator[]({h - 1, x}).possibilities &= ~GoesDown;
        }
        for (auto y = 0; y < w; ++y)
        {
            operator[]({y, 0}).possibilities &= ~GoesLeft;
            operator[]({y, w - 1}).possibilities &= ~GoesRight;
        }

        for (auto& cell : grid)
        {
            if (cell.trace == Trace::Obstruction)
            {
                if (!updateNeighbors(cell.loc))
                {
                    throw std::invalid_argument{"Initial grid inconsistent"};
                }
            }
        }

        for (auto& cell : grid)
        {
            if (!cell.setTrace(*this))
            {
                throw std::invalid_argument{"Initial grid inconsistent"};
            }
        }
    }

    auto totalCost()
    {
        return std::ranges::fold_left(
            grid | std::views::transform([](auto& cell) { return cell.cost(); }), 0L, plus);
    }

    auto operator[](std::pair<int, int> yx) -> GridLocation&
    {
        auto [y, x] = yx;
        return grid[y * w + x];
    }

    auto fillSpeculative()
    {
        auto unknown =
            grid | std::views::filter([](auto& cell) { return cell.trace == Trace::Unknown; });
        if (unknown.empty())
        {
            return true;
        }
        auto& cell = unknown.front();
        if (cell.possibilities.count() == 0)
        {
            return false;
        }
        if (cell.possibilities.count() == 1)
        {
            throw std::logic_error{"speculative called with forced entries remaining"};
        }
        auto possibilities = cell.possibilities;
        auto options = std::views::iota(0U, N - 1) |
                       std::views::filter([&](auto i) { return possibilities.test(i); });
        for (auto i : options)
        {
            auto copy = *this;
            copy[cell.loc].possibilities.reset();
            copy[cell.loc].possibilities.set(i);
            if (!copy[cell.loc].setTrace(copy))
            {
                continue;
            }
            if (copy.fillSpeculative())
            {
                *this = std::move(copy);
                assert(std::ranges::none_of(grid, [](auto& cell)
                                            { return cell.trace == Trace::Unknown; }));
                return true;
            }
        }
        return false;
    }
};

constexpr auto operator+(std::pair<int, int> lhs, std::pair<int, int> rhs)
{
    lhs.first += rhs.first;
    lhs.second += rhs.second;
    return lhs;
}

bool GridLocation::setTrace(Grid& grid)
{
    if (trace != Trace::Unknown || possibilities.count() > 1)
    {
        return true;
    }
    if (possibilities.count() == 0)
    {
        return false;
    }
    trace = traceFor(possibilities.to_ulong());
    auto [d1, d2] = dirsFrom(trace);
    auto& cell1 = grid[loc + d1];
    auto& cell2 = grid[loc + d2];
    if (cell1.trace != Trace::Unknown && cell2.trace != Trace::Unknown)
    {
        groupRep = loc + d1;
        if (cell1.rep(grid) == cell2.rep(grid))
        {
            return std::ranges::all_of(grid.grid,
                                       [&](auto& cell)
                                       {
                                           return cell.trace != Trace::Unknown &&
                                                  (cell.trace == Trace::Obstruction ||
                                                   cell.rep(grid) == cell1.rep(grid));
                                       });
        }
        grid[cell1.rep(grid)].groupRep = cell2.rep(grid);
    }
    else
    {
        if (cell1.trace != Trace::Unknown)
        {
            groupRep = cell1.rep(grid);
        }
        if (cell2.trace != Trace::Unknown)
        {
            groupRep = cell2.rep(grid);
        }
    }
    return grid.updateNeighbors(loc);
}

std::pair<int, int> GridLocation::rep(Grid& grid)
{
    auto down2 = grid[grid[groupRep].groupRep];
    if (down2.groupRep == groupRep)
    {
        return groupRep;
    }
    groupRep = down2.rep(grid);
    return groupRep;
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto grid = Grid(readAllLines(input));
    grid.initialPrune();
    auto part1 = grid.totalCost();
    [[maybe_unused]] auto res = grid.fillSpeculative();
    assert(res);
    return {part1, grid.totalCost()};
}
} // namespace aoc
