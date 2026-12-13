#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <ranges>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <vector>

/* https://adventofcode.com/2026/day/10
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 10;
using Solution = Solution_t<YEAR, DAY>;

namespace
{

template <typename T, size_t N> struct InPlaceVector
{
    std::array<T, N> data{};
    size_t count{};

    using iterator = T*;
    using const_iterator = const T*;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;

    [[nodiscard]] constexpr auto size() const
    {
        return count;
    }

    // NOLINTNEXTLINE
    constexpr auto push_back(const T& t)
    {
        data[count++] = t;
    }

    // NOLINTNEXTLINE
    constexpr auto push_back(T&& t)
    {
        data[count++] = std::move(t);
    }

    constexpr auto&& operator[](this auto&& self, size_t i)
    {
        return std::forward_like<decltype(self)>(self.data[i]);
    }

    constexpr auto begin(this auto&& self)
    {
        return self.data.begin();
    }

    constexpr auto end(this auto&& self)
    {
        return std::next(self.data.begin(), self.count);
    }

    constexpr auto operator==(const InPlaceVector<T, N>& o) const
    {
        return count == o.count && rg::all_of(vw::zip_transform([](const auto& lhs, const auto& rhs)
                                                                { return lhs == rhs; }, *this, o),
                                              std::identity{});
    }

    struct Hasher
    {
        size_t operator()(const InPlaceVector<T, N>& vec) const
        {
            return rg::fold_left(vec, 0UZ,
                                 [](size_t acc, const T& next)
                                 // NOLINTNEXTLINE
                                 { return (acc << 13 | acc >> 51) ^ std::hash<T>{}(next); });
        }
    };
};

auto charLocations(const std::vector<std::string>& maze, char needle)
{
    auto locations =
        vw::enumerate(maze) |
        vw::transform(
            [](auto indexedRow)
            {
                auto [y, row] = indexedRow;
                return vw::enumerate(row) |
                       vw::transform(
                           [=](auto indexedCell)
                           {
                               auto [x, c] = indexedCell;
                               return std::make_tuple(
                                   std::make_pair(static_cast<char>(y), static_cast<char>(x)), c);
                           });
            }) |
        vw::join;

    return locations |
           vw::filter(
               [=](auto loc)
               {
                   auto [coords, c] = loc;
                   return c == needle;
               }) |
           vw::keys | toVec;
}

auto dfs(auto& maze, auto coords)
{
    auto dist = 0L;
    auto frontier = std::vector{coords};
    auto nextFrontier = decltype(frontier){};
    while (!frontier.empty())
    {
        ++dist;
        for (auto [y, x] : frontier)
        {
            for (auto [dy, dx] : DIRS4)
            {
                auto& neighbour = maze[y + dy][x + dx];
                if (neighbour == 'S')
                {
                    return dist;
                }
                if (neighbour == '.')
                {
                    neighbour = 'F';
                    nextFrontier.emplace_back(y + dy, x + dx);
                }
            }
        }
        std::swap(frontier, nextFrontier);
        nextFrontier.clear();
    }
    throw std::invalid_argument{"No path found"};
}

// NB: mutates maze
auto part1(std::vector<std::string>& maze)
{
    // Puzzle contains text that says 2 robots cannot occupy the same location, but the input data
    // shows all robots are isolated from each other.  So we can just look at each robot in serial.
    // Each maze also has a wall all the way around, so no bounds checking is required

    auto robots = charLocations(maze, '@');
    return rg::fold_left(robots | vw::transform([&](auto r) { return dfs(maze, r); }), 0L, plus);
}

struct MitMSolver
{
    [[maybe_unused]] constexpr static auto MaxRobots = 12UZ;
    using Coord = uint16_t;
    using CoordList = InPlaceVector<Coord, MaxRobots>;
    using Direction = int;
    using Seen = std::unordered_set<CoordList, CoordList::Hasher>;

    std::string maze;
    int w;
    std::array<Direction, 4> directions;

    MitMSolver(const std::vector<std::string>& mazeRows)
        : maze{std::from_range, mazeRows | vw::join}, w{static_cast<int>(mazeRows.front().size())},
          directions{1, -1, w, -w}
    {
    }

    [[nodiscard]] auto moveForward(Direction dir) const
    {
        return [this, dir](Coord coord) -> Coord
        {
            auto nextCoord = coord + dir;
            return maze[nextCoord] != '#' ? nextCoord : coord;
        };
    }

    [[nodiscard]] auto moveBackward(Direction dir) const
    {
        return [dir, this](Coord coord) -> InPlaceVector<Coord, 2>
        {
            auto ret = InPlaceVector<Coord, 2>{};
            {
                auto prevCoord = coord - dir;
                if (maze[prevCoord] != '#')
                {
                    ret.push_back(prevCoord);
                }
            }
            {
                auto nextCoord = coord + dir;
                if (maze[nextCoord] == '#')
                {
                    ret.push_back(coord);
                }
            }

            return ret;
        };
    }

    [[nodiscard]] auto nextCoords(const CoordList& coords) const
    {
        return directions |
               vw::transform(
                   [&](Direction dir) -> CoordList
                   { return vw::transform(coords, moveForward(dir)) | rg::to<CoordList>(); });
    }

    [[nodiscard]] auto prevCoordsFor(Direction dir) const
    {
        return [dir, this](const CoordList& coords)
        {
            const auto quanta = coords | vw::transform(moveBackward(dir)) |
                                rg::to<InPlaceVector<InPlaceVector<Coord, 2>, MaxRobots>>();
            const auto counts = quanta | vw::transform([](auto p) { return p.size(); }) |
                                rg::to<InPlaceVector<size_t, MaxRobots>>();
            const auto total = rg::fold_left(counts, 1, times);
            return vw::iota(0UZ, total) | vw::transform(
                                              [=](auto n)
                                              {
                                                  auto ret = CoordList{};
                                                  for (auto i = 0U; i < quanta.size(); i++)
                                                  {
                                                      ret.push_back(quanta[i][n % counts[i]]);
                                                      n /= counts[i];
                                                  }
                                                  return ret;
                                              });
        };
    }

    [[nodiscard]] auto prevCoords(const CoordList& coords) const
    {

        return directions |
               vw::transform([&](Direction dir) { return prevCoordsFor(dir)(coords); }) | vw::join;
    }

    [[nodiscard]] static auto doNext(std::vector<CoordList>& frontier,
                                     std::vector<CoordList>& nextFrontier, Seen& seen,
                                     const Seen& seenDest, auto&& fingerPrint, auto&& next)
    {
        for (const CoordList& coords : frontier)
        {
            for (const CoordList& nextCoords : next(coords))
            {
                auto fp = fingerPrint(nextCoords);
                if (seen.contains(fp))
                {
                    continue;
                }
                if (seenDest.contains(fp))
                {
                    return true;
                }
                nextFrontier.push_back(nextCoords);
                seen.insert(fp);
            }
        }
        std::swap(frontier, nextFrontier);
        nextFrontier.clear();
        return false;
    }

    [[nodiscard]] auto mitmDfs(char startSymbol, char endSymbol) const
    {
        // TODO: This relies on the robots and the shelters being in the same relative order
        auto start =
            indicesWhere(maze, [=](auto c) { return c == startSymbol; }) | rg::to<CoordList>();
        auto end = indicesWhere(maze, [=](auto c) { return c == endSymbol; }) | rg::to<CoordList>();
        auto fingerPrint = std::identity{};
        // auto fingerPrint = [](const CoordList& coords) -> std::string
        // {
        //     return {
        //         std::from_range,
        //         coords |
        //             vw::transform([](auto c)
        //                           // NOLINTNEXTLINE
        //                           { return std::array<char, 2>{char(c & 0xFF), char(c >> 8)}; })
        //                           |
        //             vw::join};
        // };
        auto seenStart = Seen{fingerPrint(start)};
        auto seenEnd = Seen{fingerPrint(end)};

        auto d = 0L;
        auto frontierStart = std::vector<CoordList>{start};
        auto frontierEnd = std::vector<CoordList>{end};
        auto nextFrontier = std::vector<CoordList>{};

        auto next = [&](const CoordList& coords) { return nextCoords(coords); };
        auto prev = [&](const CoordList& coords) { return prevCoords(coords); };

        while (!frontierStart.empty())
        {
            ++d;
            if (seenEnd.size() > seenStart.size())
            {
                if (doNext(frontierStart, nextFrontier, seenStart, seenEnd, fingerPrint, next))
                {
                    return d;
                }
            }
            else
            {
                if (doNext(frontierEnd, nextFrontier, seenEnd, seenStart, fingerPrint, prev))
                {
                    return d;
                }
            }
        }

        throw std::invalid_argument{"No solution"};
    }
};

auto part2(const std::vector<std::string>& maze)
{
    auto solver = MitMSolver{maze};
    return solver.mitmDfs('@', 'S');
}

} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    auto maze = readAllLines(input);
    auto nonBlank = [](const auto& row) { return !row.empty(); };
    auto mazes =
        maze | vw::chunk_by([&](const auto&, const auto& second) { return nonBlank(second); }) |
        vw::transform([&](const auto& chunk) { return chunk | vw::filter(nonBlank) | toVec; }) |
        toVec;

    // do part2 first so part1 can modify
    auto sol = Solution{};
    sol.part2 = rg::fold_left(mazes | vw::transform(part2), 1L, times);

    sol.part1 = rg::fold_left(mazes | vw::transform(part1), 1L, times);
    return sol;
}
} // namespace aoc
