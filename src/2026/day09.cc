#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <cassert>
#include <ranges>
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
using Component = uint16_t;

enum class Direction : uint8_t
{
    Up,
    Down,
    Left,
    Right,
};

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

constexpr auto v(Direction d)
{
    return static_cast<size_t>(d);
}

constexpr auto v(Trace t)
{
    return static_cast<size_t>(t);
}

constexpr auto NormalTraceCount = v(Trace::Obstruction);
constexpr auto TraceCount = v(Trace::Unknown) + 1U;
constexpr auto DirectionCount = v(Direction::Right) + 1U;

constexpr auto normalTraces()
{
    return std::views::iota(0U, NormalTraceCount) |
           std::views::transform([](auto i) { return static_cast<Trace>(i); });
}

constexpr auto allDirections()
{
    return std::views::iota(0U, DirectionCount) |
           std::views::transform([](auto i) { return static_cast<Direction>(i); });
}

constexpr auto opposite(Direction d)
{
    using enum Direction;
    switch (d)
    {
    case Up:
        return Down;
    case Down:
        return Up;
    case Left:
        return Right;
    case Right:
        return Left;
    }
    std::unreachable();
}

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

constexpr auto vectors = []
{
    using enum Direction;
    auto ret = std::array<std::pair<int, int>, 4>{};
    ret[v(Up)] = {-1, 0};
    ret[v(Down)] = {1, 0};
    ret[v(Left)] = {0, -1};
    ret[v(Right)] = {0, 1};
    return ret;
}();

constexpr auto directionTraces = []
{
    using enum Direction;
    using enum Trace;
    auto ret = std::array<std::array<bool, NormalTraceCount>, DirectionCount>{};
    auto set = [&](Direction d, auto... ts) { ((ret[v(d)][v(ts)] = true), ...); };
    set(Up, Ul, Ud, Ur);
    set(Left, Ul, Ld, Lr);
    set(Down, Ud, Ld, Dr);
    set(Right, Ur, Lr, Dr);
    return ret;
}();

// Begin totally unnecessary compile time machinery - almost certainly easier to just hardcode a
// couple arrays/switch statements
constexpr auto traceDirections = []
{
    auto ret = std::array<std::array<std::pair<int, int>, 2>, NormalTraceCount>{};

    for (auto t : normalTraces())
    {
        std::ranges::copy(std::views::iota(0U, DirectionCount) |
                              std::views::filter([=](auto d) { return directionTraces[d][v(t)]; }) |
                              std::views::transform([=](auto d) { return vectors[d]; }),
                          ret[v(t)].begin());
    }
    return ret;
}();

constexpr auto directions(Trace t) -> std::array<std::pair<int, int>, 2>
{
    if (v(t) >= NormalTraceCount)
    {
        throw std::logic_error{"Invalid trace for directions"};
    }
    return traceDirections[v(t)];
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
    for (auto i = 0UL; i < TraceCount; ++i)
    {
        ret[mask(i)] = static_cast<Trace>(i);
    }
    return ret;
}();

struct NeighbourInfo
{
    std::pair<int, int> direction;
    uint8_t maskTo{};
    uint8_t maskFrom{};

    static constexpr auto traceGoes(Direction d)
    {
        return [=](Trace t) { return directionTraces[v(d)][v(t)]; };
    }

    static constexpr auto maskFor(Direction d) -> uint8_t
    {
        return std::ranges::fold_left(normalTraces() | std::views::filter(traceGoes(d)), 0U,
                                      [](auto msk, auto t) { return msk |= mask(t); });
    }

    constexpr NeighbourInfo() = default;
    constexpr NeighbourInfo(Direction d)
        : direction(vectors[v(d)]), maskTo(maskFor(d)), maskFrom(maskFor(opposite(d)))
    {
    }
};

constexpr auto neighbourInfos = []
{
    auto ret = std::array<NeighbourInfo, 4>{};
    std::ranges::copy(allDirections() |
                          std::views::transform([](auto d) { return NeighbourInfo{d}; }),
                      ret.begin());
    return ret;
}();

constexpr auto directionMask(Direction d)
{
    return neighbourInfos[v(d)].maskTo;
}
// End totally unnecessary machinery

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

template <typename T> struct DisjointSet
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

struct GridLocation;

constexpr auto indexForWidth(int w)
{
    return [=](std::pair<int, int> coords)
    {
        auto [y, x] = coords;
        return y * w + x;
    };
}

struct Grid
{
    int h;
    int w;
    DisjointSet<Component> components;
    std::vector<uint8_t> domains;

    Grid(const std::vector<std::string>& input);

    [[nodiscard]] auto operator[](int index) -> GridLocation;
    [[nodiscard]] auto cellAt(int index) -> GridLocation;
    [[nodiscard]] auto grid();

    [[nodiscard]] auto updateNeighbours(int index) -> bool;
    auto initialPrune() -> void;
    [[nodiscard]] auto fillSpeculative() -> bool;
    [[nodiscard]] auto totalCost() -> long;

    [[nodiscard]] auto dirsFor(Trace t) const -> std::array<int, 2>
    {
        auto ret = std::array<int, 2>{};
        std::ranges::copy(directions(t) | std::views::transform(indexForWidth(w)), ret.begin());
        return ret;
    }
};

struct GridLocation
{
    int index;
    Grid* grid;

    [[nodiscard]] auto trace() const -> Trace
    {
        auto trace = traces[domain()];
        assert((trace == Trace::Unknown) == (isUnknown()));
        return trace;
    }

    [[nodiscard]] auto coords() const -> std::pair<int, int>
    {
        return std::make_pair(index / grid->w, index % grid->w);
    }

    [[nodiscard]] auto domain() const -> uint8_t&
    {
        return grid->domains[index];
    }

    [[nodiscard]] auto narrow(bool isConnected, uint8_t msk) const -> bool
    {
        // we don't want to change the Unknown flag, only fix() does that
        // obstruction does not need to be maintained - isConnected should always be false, and
        // obstruction should be set in ~msk
        constexpr auto keepBits = mask(Trace::Unknown);
        domain() &= keepBits | (isConnected ? msk : ~msk);
        return fix();
    }

    [[nodiscard]] auto isUnknown() const -> bool
    {
        return domain() & mask(Trace::Unknown);
    }

    [[nodiscard]] auto isObstruction() const -> bool
    {
        return traces[domain()] == Trace::Obstruction;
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

Grid::Grid(const std::vector<std::string>& input)
    : h{static_cast<int>(input.size())}, w{static_cast<int>(input.front().size())},
      components{static_cast<Component>(h * w)}, domains{parseGrid(input)}
{
    assert(h * w <= std::numeric_limits<Component>::max());
}

auto Grid::grid()
{
    return std::views::iota(0, h * w) |
           std::views::transform([&](auto index) { return cellAt(index); });
}

auto Grid::updateNeighbours(int index) -> bool
{
    if (cellAt(index).isUnknown())
    {
        throw std::logic_error{"Update neighbours called on unknown cell"};
    }
    const auto& cell = cellAt(index);
    auto [y, x] = cell.coords();
    const auto t = cell.domain();
    for (auto [dir, maskTo, maskFrom] : neighbourInfos)
    {
        auto [dy, dx] = dir;
        auto nx = x + dx;
        auto ny = y + dy;
        if (nx < 0 || nx >= w || ny < 0 || ny >= h)
        {
            continue;
        }
        auto nIndex = ny * w + nx;
        if (!cellAt(nIndex).narrow(maskTo & t, maskFrom))
        {
            return false;
        }
    }
    return true;
}

auto Grid::initialPrune() -> void
{
    using enum Direction;
    auto success = true;
    for (auto x = 0; x < w; ++x)
    {
        success &= cellAt(x).narrow(false, directionMask(Up));
        success &= cellAt(w * (h - 1) + x).narrow(false, directionMask(Down));
    }
    for (auto y = 0; y < h; ++y)
    {
        success &= cellAt(w * y).narrow(false, directionMask(Left));
        success &= cellAt(w * y + w - 1).narrow(false, directionMask(Right));
    }

    for (const auto& cell : grid())
    {
        success &= cell.fix();
    }

    if (!success)
    {
        throw std::invalid_argument{"Initial grid inconsistent"};
    }
}

auto Grid::totalCost() -> long
{
    return std::ranges::fold_left(
        grid() | std::views::transform([](const auto& cell) { return cell.cost(); }), 0L, plus);
}

auto Grid::operator[](int index) -> GridLocation
{
    return GridLocation{.index = index, .grid = this};
}

auto Grid::cellAt(int index) -> GridLocation
{
    return operator[](index);
}

auto Grid::fillSpeculative() -> bool
{
    auto unknown = grid() | std::views::filter([](const auto& cell) { return cell.isUnknown(); });
    if (unknown.empty())
    {
        return true;
    }

    const auto& cell = unknown.front();
    auto options = cell.domain() & ~mask(Trace::Unknown);
    while (options)
    {
        auto bit = options & ~(options - 1);
        options ^= bit;
        auto copy = *this;

        copy[cell.index].domain() = bit | mask(Trace::Unknown);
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

auto GridLocation::fix() const -> bool
{
    uint8_t remaining = domain() & ~mask(Trace::Unknown);
    // check this first to catch if a previously fixed location got reduced to 0
    if (remaining == 0)
    {
        return false;
    }

    if (!isUnknown())
    {
        return true;
    }

    if (traces[remaining] == Trace::Unknown)
    {
        return true;
    }

    domain() = remaining;

    if (trace() != Trace::Obstruction)
    {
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
                                               return !cell.isUnknown() &&
                                                      (cell.isObstruction() ||
                                                       cell.component() == comp);
                                           });
            }
        }
    }
    return grid->updateNeighbours(index);
}

auto GridLocation::component() const -> int
{
    return grid->components.find(index);
}

auto GridLocation::merge(const GridLocation& o) const -> bool
{
    return grid->components.merge(index, o.index);
}

auto GridLocation::cost() const -> long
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
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto lines = readAllLines(input);
    auto grid = Grid(lines);
    grid.initialPrune();
    auto part1 = grid.totalCost();
    [[maybe_unused]] auto res = grid.fillSpeculative();
    assert(res);
    return {part1, grid.totalCost()};
}
} // namespace aoc
