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

constexpr auto directions(Trace t) -> std::vector<std::pair<int, int>>
{
    constexpr auto up = std::make_pair(-1, 0);
    constexpr auto left = std::make_pair(0, -1);
    constexpr auto down = -1 * up;
    constexpr auto right = -1 * left;
    using enum Trace;
    switch (t)
    {
    case Ul:
        return {up, left};
    case Ud:
        return {up, down};
    case Ur:
        return {up, right};
    case Ld:
        return {left, down};
    case Lr:
        return {left, right};
    case Dr:
        return {down, right};
    case Obstruction:
    case Unknown:
        return {};
    }
    std::unreachable();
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

    [[nodiscard]] auto operator[](int index) -> GridLocation<T>;
    [[nodiscard]] auto grid();

    [[nodiscard]] auto updateNeighbours(int index) -> bool;
    auto initialPrune() -> void;
    [[nodiscard]] auto fillSpeculative() -> bool;
    [[nodiscard]] auto totalCost() -> long;

    auto dirsFor(Trace t) -> std::vector<int>
    {
        return directions(t) |
               std::views::transform(
                   [&](auto dir)
                   {
                       auto [y, x] = dir;
                       return static_cast<int>(w) * y + x;
                   }) |
               toVec;
    }
};

template <typename T> struct GridLocation
{
    int index;
    Grid<T>* grid;

    [[nodiscard]] auto trace() const -> Trace
    {
        auto trace = traces[possibilities()];
        assert((trace == Trace::Unknown) == (isUnknown()));
        return trace;
    }

    [[nodiscard]] auto coords() const -> std::pair<int, int>
    {
        return std::make_pair(index / grid->w, index % grid->w);
    }

    [[nodiscard]] auto possibilities() const -> uint8_t&
    {
        return grid->domains[index];
    }

    [[nodiscard]] auto narrow(bool isConnected, uint8_t msk) const -> bool
    {
        constexpr auto keepBits = mask(Trace::Unknown) | mask(Trace::Obstruction);
        possibilities() &= keepBits | (isConnected ? msk : ~msk);
        return fix();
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
    [[nodiscard]] auto cost() const -> long;
    [[nodiscard]] auto merge(const GridLocation& o) const -> bool;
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
    return std::views::iota(0, static_cast<int>(h * w)) |
           std::views::transform([&](auto coords) { return operator[](coords); });
}

constexpr auto directionMasks = []
{
    auto vals = DIRS4 | std::views::transform(
                            [](auto d)
                            {
                                auto msk = uint8_t{};
                                for (auto i = 0U; i < N; ++i)
                                {
                                    auto tDirs = directions(static_cast<Trace>(i));
                                    if (std::ranges::find(tDirs, d) != tDirs.end())
                                    {
                                        msk |= mask(i);
                                    }
                                }
                                auto [y, x] = d;
                                return std::make_pair(std::make_pair(y, x), msk);
                            });
    using T = decltype(vals | toVec)::value_type;

    auto ret = std::array<T, 4>{};
    std::ranges::copy(vals, ret.begin());
    return ret;
}();

constexpr auto directionMask(std::pair<int, int> dir)
{
    const auto* const it = std::ranges::find(directionMasks, dir, [](auto dm) { return dm.first; });
    if (it == directionMasks.end())
    {
        return decltype(it->second){};
    }
    return it->second;
}

constexpr auto neigbourInfo = []
{
    auto vals = directionMasks | std::views::transform(
                                     [](auto dm)
                                     {
                                         auto [dir, mask] = dm;
                                         return std::make_tuple(dir, mask, directionMask(-1 * dir));
                                     });
    using T = decltype(vals | toVec)::value_type;
    auto ret = std::array<T, 4>{};
    std::ranges::copy(vals, ret.begin());
    return ret;
}();

template <typename T> auto Grid<T>::updateNeighbours(int index) -> bool
{
    if (operator[](index).isUnknown())
    {
        throw std::logic_error{"Update neighbours called on unknown cell"};
    }
    const auto& cell = operator[](index);
    auto [y, x] = cell.coords();
    const auto t = cell.possibilities();
    for (auto [dir, test, msk] : neigbourInfo)
    {
        auto [dy, dx] = dir;
        auto nx = x + dx;
        auto ny = y + dy;
        if (nx < 0 || nx >= w || ny < 0 || ny >= h)
        {
            continue;
        }
        auto nIndex = ny * w + nx;
        if (!operator[](nIndex).narrow(test & t, msk))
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
        std::ignore = operator[](x).narrow(false, directionMask({-1, 0}));
        std::ignore = operator[](w*(h - 1) + x).narrow(false, directionMask({1, 0}));
    }
    for (auto y = 0; y < h; ++y)
    {
        std::ignore = operator[](w * y).narrow(false, directionMask({0, -1}));
        std::ignore = operator[](w * y + w - 1).narrow(false, directionMask({0, 1}));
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

template <typename T> auto Grid<T>::operator[](int index) -> GridLocation<T>
{
    return GridLocation{.index = index, .grid = this};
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
        copy[cell.index].possibilities() = mask(i) | mask(Trace::Unknown);
        if (!copy[cell.index].fix())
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

    for (auto d : grid->dirsFor(trace()))
    {
        auto neighbour = (*grid)[index + d];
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
    return grid->updateNeighbours(index);
}

template <typename T> auto GridLocation<T>::component() const -> int
{
    return grid->components.find(index);
}

template <typename T> auto GridLocation<T>::merge(const GridLocation& o) const -> bool
{
    return grid->components.merge(index, o.index);
}

template <typename T> auto GridLocation<T>::cost() const -> long
{
    auto [y, x] = coords();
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
