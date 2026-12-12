#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <functional>
#include <ranges>
#include <set>
#include <stdexcept>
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

auto charLocations(const std::vector<std::string>& maze, char needle)
{
    auto locations =
        vw::enumerate(maze) |
        vw::transform(
            [](auto indexedRow)
            {
                auto [y, row] = indexedRow;
                return vw::enumerate(row) | vw::transform(
                                                [=](auto indexedCell)
                                                {
                                                    auto [x, c] = indexedCell;
                                                    return std::make_tuple(std::make_pair(y, x), c);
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
    using Coord = std::pair<long, long>;
    using CoordList = std::vector<Coord>;
    using Direction = decltype(DIRS4.front());
    std::vector<std::string> maze;

    [[nodiscard]] auto moveForward(Direction dir) const
    {
        return [=, maze = maze](auto coord)
        {
            auto nextCoords = coord + dir;
            auto [y, x] = nextCoords;
            return maze[y][x] != '#' ? nextCoords : coord;
        };
    }

    [[nodiscard]] auto moveBackward(Direction dir) const
    {
        return [dir, this](auto coord)
        {
            auto ret = std::pair<std::optional<Coord>, std::optional<Coord>>{};
            {
                auto prevCoords = coord - dir;
                auto [y, x] = prevCoords;
                if (maze[y][x] != '#')
                {
                    ret.second = prevCoords;
                }
            }
            {
                auto nextCoords = coord + dir;
                auto [y, x] = nextCoords;
                if (maze[y][x] == '#')
                {
                    ret.first = coord;
                }
                else
                {
                    // ret.first is always populated unless both are empty
                    std::swap(ret.first, ret.second);
                }
            }

            return ret;
        };
    }

    [[nodiscard]] auto nextCoords(const CoordList& coords) const
    {
        return DIRS4 | vw::transform([&](Direction dir)
                                     { return coords | vw::transform(moveForward(dir)) | toVec; });
    }

    [[nodiscard]] auto prevCoordsFor(Direction dir) const
    {
        return [dir, this](const CoordList& coords)
        {
            const auto quanta = coords | vw::transform(moveBackward(dir)) | toVec;
            const auto counts =
                quanta |
                vw::transform([](auto p) { return (p.first ? 1 : 0) + (p.second ? 1 : 0); }) |
                toVec;
            const auto total = rg::fold_left(counts, 1, times);
            return vw::iota(0, total) |
                   vw::transform(
                       [=](auto n)
                       {
                           auto ret = CoordList{};
                           ret.reserve(quanta.size());
                           for (auto i = 0U; i < quanta.size(); i++)
                           {
                               ret.push_back(n % counts[i] == 0 ? *quanta[i].first
                                                                : *quanta[i].second);
                               n /= counts[i];
                           }
                           return ret;
                       });
        };
    }

    [[nodiscard]] auto prevCoords(const CoordList& coords) const
    {

        return DIRS4 | vw::transform([&](Direction dir) { return prevCoordsFor(dir)(coords); }) |
               vw::join;
    }

    [[nodiscard]] static auto doNext(std::vector<CoordList>& frontier,
                                     std::vector<CoordList>& nextFrontier,
                                     std::set<CoordList>& seen, const std::set<CoordList>& seenDest,
                                     auto&& next)
    {
        for (const CoordList& coords : frontier)
        {
            for (const CoordList& nextCoords : next(coords))
            {
                if (seen.contains(nextCoords))
                {
                    continue;
                }
                if (seenDest.contains(nextCoords))
                {
                    return true;
                }
                nextFrontier.push_back(nextCoords);
                seen.insert(nextCoords);
            }
        }
        std::swap(frontier, nextFrontier);
        nextFrontier.clear();
        return false;
    }

    [[nodiscard]] auto mitmDfs(const CoordList& start, const CoordList& end) const
    {
        auto seenStart = std::set<CoordList>{start};
        auto seenEnd = std::set<CoordList>{end};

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
                if (doNext(frontierStart, nextFrontier, seenStart, seenEnd, next))
                {
                    return d;
                }
            }
            else
            {
                if (doNext(frontierEnd, nextFrontier, seenEnd, seenStart, prev))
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
    auto solver = MitMSolver{.maze = maze};
    return solver.mitmDfs(charLocations(maze, '@'), charLocations(maze, 'S'));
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
