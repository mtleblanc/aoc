#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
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

constexpr auto N = static_cast<unsigned>(Trace::Unknown) + 1U;

constexpr auto traceFor(char c)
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

constexpr auto mask(unsigned i)
{
    return 1U << i;
}

constexpr auto mask(Trace t)
{
    return mask(static_cast<unsigned>(t));
}

constexpr auto traces = []
{
    auto ret = std::array<Trace, 256>{};
    ret.fill(Trace::Unknown);
    for (auto i = 0UL; i < N; ++i)
    {
        ret[mask(i)] = static_cast<Trace>(i);
    }
    return ret;
}();

constexpr auto domainFor(char c) -> uint8_t
{
    auto t = traceFor(c);
    if (t == Trace::Unknown)
    {
        return static_cast<uint8_t>(-1) & ~mask(Trace::Obstruction);
    }
    // Mark unknown at start until fix is called
    return mask(Trace::Unknown) | mask(t);
}

template <typename... Traces>
    requires(std::same_as<Trace, Traces> && ...)
constexpr auto bitsFor(Traces... ts) -> size_t
{
    return (mask(ts) | ...);
}

constexpr uint8_t GoesUp{bitsFor(Trace::Ul, Trace::Ud, Trace::Ur)};
constexpr uint8_t GoesLeft{bitsFor(Trace::Ul, Trace::Ld, Trace::Lr)};
constexpr uint8_t GoesDown{bitsFor(Trace::Ud, Trace::Ld, Trace::Dr)};
constexpr uint8_t GoesRight{bitsFor(Trace::Ur, Trace::Lr, Trace::Dr)};
constexpr uint8_t UnkObs{bitsFor(Trace::Obstruction, Trace::Unknown)};

constexpr auto Up = std::make_pair(-1, 0);
constexpr auto Left = std::make_pair(0, -1);
constexpr auto Down = -1 * Up;
constexpr auto Right = -1 * Left;

constexpr auto dirsFor(Trace t) -> std::vector<std::pair<int, int>>
{
    using enum Trace;
    switch (t)
    {
    case Ul:
        return {Up, Left};
    case Ud:
        return {Up, Down};
    case Ur:
        return {Up, Right};
    case Ld:
        return {Left, Down};
    case Lr:
        return {Left, Right};
    case Dr:
        return {Down, Right};
    case Obstruction:
    case Unknown:
        return {};
    }
    std::unreachable();
}

template <typename T = unsigned short> struct DisjointSet
{
    std::vector<T> representatives;
    DisjointSet(T capacity) : representatives{std::from_range, std::views::iota(T{}, capacity)} {}

    T find(T x)
    {
        while (x != representatives[x])
        {
            representatives[x] = representatives[representatives[x]];
            x = representatives[x];
        }
        return x;
    }

    bool merge(T lhs, T rhs)
    {
        lhs = find(lhs);
        rhs = find(rhs);
        if (lhs == rhs)
        {
            return false;
        }
        representatives[lhs] = rhs;
        return true;
    }
};

constexpr auto coordsFor(long h, long w)
{
    return std::views::cartesian_product(std::views::iota(0, h), std::views::iota(0, w));
}

template <typename T> struct GridLocation;

template <typename T> struct Grid
{
    long h;
    long w;
    DisjointSet<T> components;
    std::vector<uint8_t> domains;

    Grid(const std::vector<std::string>& input);

    [[nodiscard]] auto index(std::pair<int, int> loc) const -> int
    {
        auto [y, x] = loc;
        return y * static_cast<int>(w) + x;
    }

    [[nodiscard]] auto operator[](std::pair<int, int> yx) -> GridLocation<T>;
    [[nodiscard]] auto grid();

    [[nodiscard]] auto left(const auto& cell) -> GridLocation<T>;
    [[nodiscard]] auto right(const auto& cell) -> GridLocation<T>;
    [[nodiscard]] auto up(const auto& cell) -> GridLocation<T>;
    [[nodiscard]] auto down(const auto& cell) -> GridLocation<T>;

    [[nodiscard]] auto updateNeighbors(std::pair<int, int> coords) -> bool;
    auto initialPrune() -> void;
    [[nodiscard]] auto fillSpeculative() -> bool;
    [[nodiscard]] auto totalCost() -> long;
};

template <typename T> struct GridLocation
{
    std::pair<int, int> coords;
    Grid<T>* grid;

    [[nodiscard]] auto trace() const -> Trace
    {
        auto trace = traces[possibilities()];
        assert((trace == Trace::Unknown) == (isUnknown()));
        return trace;
    }

    [[nodiscard]] auto possibilities() const -> uint8_t&
    {
        return grid->domains[grid->index(coords)];
    }

    [[nodiscard]] auto isUnknown() const -> bool
    {
        return possibilities() & mask(Trace::Unknown);
    }

    [[nodiscard]] auto isObstruction() const -> bool
    {
        return traces[possibilities()] == Trace::Obstruction;
    }

    [[nodiscard]] auto fix() const -> bool;
    [[nodiscard]] auto component() const -> int;
    [[nodiscard]] auto merge(const GridLocation& o) const -> bool;
    [[nodiscard]] constexpr auto cost() const -> long;
};

auto parseGrid(const std::vector<std::string>& input)
{
    return input | std::views::join | std::views::transform(domainFor) | toVec;
}

template <typename T>
Grid<T>::Grid(const std::vector<std::string>& input)
    : h{std::ssize(input)}, w{std::ssize(input.front())}, components{static_cast<T>(h * w)},
      domains{parseGrid(input)}
{
}

template <typename T> auto Grid<T>::grid()
{
    return coordsFor(h, w) | std::views::transform([&](auto coords) { return operator[](coords); });
}

template <typename T> auto Grid<T>::updateNeighbors(std::pair<int, int> coords) -> bool
{
    if (operator[](coords).isUnknown())
    {
        throw std::logic_error{"Update neighbors called on unknown cell"};
    }
    const auto& cell = operator[](coords);
    auto [y, x] = coords;
    const auto t = cell.trace();
    if (x > 0)
    {
        left(cell).possibilities() &= UnkObs | (GoesLeft & mask(t) ? GoesRight : ~GoesRight);
        if (!left(cell).fix())
        {
            return false;
        }
    }
    if (x < w - 1)
    {
        right(cell).possibilities() &= UnkObs | (GoesRight & mask(t) ? GoesLeft : ~GoesLeft);
        if (!right(cell).fix())
        {
            return false;
        }
    }
    if (y > 0)
    {
        up(cell).possibilities() &= UnkObs | (GoesUp & mask(t) ? GoesDown : ~GoesDown);
        if (!up(cell).fix())
        {
            return false;
        }
    }
    if (y < h - 1)
    {
        down(cell).possibilities() &= UnkObs | (GoesDown & mask(t) ? GoesUp : ~GoesUp);
        if (!down(cell).fix())
        {
            return false;
        }
    }
    return true;
};

template <typename T> auto Grid<T>::initialPrune() -> void
{
    for (auto x = 0; x < w; ++x)
    {
        domains[index({0, x})] &= ~GoesUp;
        domains[index({h - 1, x})] &= ~GoesDown;
    }
    for (auto y = 0; y < w; ++y)
    {
        domains[index({y, 0})] &= ~GoesLeft;
        domains[index({y, w - 1})] &= ~GoesRight;
    }

    for (const auto& cell : grid())
    {
        if (!cell.fix())
        {
            throw std::invalid_argument{"Initial grid inconsistent"};
        }
    }
}

template <typename T> auto Grid<T>::totalCost() -> long
{
    return std::ranges::fold_left(
        grid() | std::views::transform([](const auto& cell) { return cell.cost(); }), 0L, plus);
}

template <typename T> auto Grid<T>::operator[](std::pair<int, int> yx) -> GridLocation<T>
{
    return GridLocation{.coords = yx, .grid = this};
}

template <typename T> auto Grid<T>::left(const auto& cell) -> GridLocation<T>
{
    return operator[](cell.coords + std::make_pair(0, -1));
}

template <typename T> auto Grid<T>::right(const auto& cell) -> GridLocation<T>
{
    return operator[](cell.coords + std::make_pair(0, 1));
}

template <typename T> auto Grid<T>::up(const auto& cell) -> GridLocation<T>
{
    return operator[](cell.coords + std::make_pair(-1, 0));
}

template <typename T> auto Grid<T>::down(const auto& cell) -> GridLocation<T>
{
    return operator[](cell.coords + std::make_pair(1, 0));
}

template <typename T> auto Grid<T>::fillSpeculative() -> bool
{
    auto unknown = grid() | std::views::filter([](const auto& cell) { return cell.isUnknown(); });
    if (unknown.empty())
    {
        return true;
    }

    const auto& cell = unknown.front();
    if (cell.possibilities() == 0)
    {
        return false;
    }
    auto possibilities = cell.possibilities();
    auto options = std::views::iota(0U, N - 1) |
                   std::views::filter([&](auto i) { return possibilities & mask(i); });
    for (auto i : options)
    {
        auto copy = *this;
        copy[cell.coords].possibilities() = mask(i) | mask(Trace::Unknown);
        if (!copy[cell.coords].fix())
        {
            continue;
        }
        if (copy.fillSpeculative())
        {
            *this = std::move(copy);
            assert(std::ranges::none_of(grid(), [](const auto& cell) { return cell.isUnknown(); }));
            return true;
        }
    }
    return false;
}

template <typename T> auto GridLocation<T>::fix() const -> bool
{
    if (!isUnknown())
    {
        return true;
    }

    uint8_t remaining = possibilities() & ~mask(Trace::Unknown);
    if (traces[remaining] == Trace::Unknown)
    {
        return true;
    }

    if (remaining == 0)
    {
        return false;
    }

    possibilities() = remaining;

    for (auto d : dirsFor(trace()))
    {
        auto neighbour = (*grid)[coords + d];
        if (neighbour.isUnknown())
        {
            continue;
        }
        if (!merge(neighbour))
        {
            auto comp = component();
            return std::ranges::all_of(grid->grid(),
                                       [&](const auto& cell)
                                       {
                                           return !cell.isUnknown() && (cell.isObstruction() ||
                                                                        cell.component() == comp);
                                       });
        }
    }
    return grid->updateNeighbors(coords);
}

template <typename T> auto GridLocation<T>::component() const -> int
{
    return grid->components.find(grid->index(coords));
}

template <typename T> auto GridLocation<T>::merge(const GridLocation& o) const -> bool
{
    return grid->components.merge(grid->index(coords), grid->index(o.coords));
}

template <typename T> constexpr auto GridLocation<T>::cost() const -> long
{
    auto [y, x] = coords;
    // NOLINTBEGIN
    auto factor = 1 + x * 1000 + y;
    using enum Trace;
    switch (trace())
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

template <typename T> Solution solveWithComponentSize(const std::vector<std::string>& input)
{
    auto grid = Grid<T>(input);
    grid.initialPrune();
    auto part1 = grid.totalCost();
    [[maybe_unused]] auto res = grid.fillSpeculative();
    assert(res);
    return {part1, grid.totalCost()};
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto lines = readAllLines(input);
    if (lines.size() * lines.front().size() < std::numeric_limits<unsigned short>::max())
    {
        return solveWithComponentSize<unsigned short>(lines);
    }
    return solveWithComponentSize<unsigned>(lines);
}
} // namespace aoc
