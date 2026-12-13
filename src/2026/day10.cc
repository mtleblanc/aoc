#include "aoc.hh"
#include "inplace_vector.hh"
#include "util.hh"
#include <algorithm>
#include <array>
#include <cassert>
#include <functional>
#include <limits>
#include <ranges>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

/* https://adventofcode.com/2026/day/10
 */
namespace aoc
{
constexpr size_t Y = 2026;
constexpr size_t D = 10;
using Solution = Solution_t<Y, D>;

namespace
{
struct AStarSolver
{
    constexpr static auto MaxRobots = 12UZ;
    constexpr static auto Robot = '@';
    constexpr static auto Shelter = 'S';
    constexpr static auto Wall = '#';
    using Coord = uint16_t;
    using CoordList = InPlaceVector<Coord, MaxRobots>;
    using Direction = int;
    using Distance = int;
    using DistanceMap = std::unordered_map<CoordList, Distance, CoordList::Hasher>;

    std::string maze;
    int width;
    std::array<Direction, 4> directions;

    std::vector<Distance> individualDistances;

    AStarSolver(const std::vector<std::string>& mazeRows)
        : maze{std::from_range, mazeRows | vw::join},
          width{static_cast<int>(mazeRows.front().size())}, directions{1, -1, width, -width},
          individualDistances(maze.size(), std::numeric_limits<Distance>::max())
    {
        // solution assumes, in addition to the below asserts, that all robots are isolated from
        // each other (problem text implies they may not be, but the input and examples satisfy
        // this) and that the boundary is all wall, so we can skip range checks
        assert(maze.size() <= static_cast<size_t>(std::numeric_limits<Coord>::max()));
        assert(rg::all_of(mazeRows, [&](const auto& row)
                          { return row.size() == static_cast<size_t>(width); }));
        assert(static_cast<size_t>(rg::count(maze, Robot)) <= MaxRobots);
        fillHeuristic();
        assert(rg::all_of(
            findAllIndices(maze, Robot), [&](auto coord)
            { return individualDistances[coord] < std::numeric_limits<Distance>::max(); }));
    }

    auto fillHeuristic() -> void
    {
        auto shelters = findAllIndices(maze, Shelter) |
                        vw::transform([](auto index) { return static_cast<Coord>(index); });
        for (auto s : shelters)
        {
            auto frontier = std::vector{s};
            individualDistances[s] = 0;
            auto nextFrontier = decltype(frontier){};
            auto depth = Distance{};
            while (!frontier.empty())
            {
                ++depth;
                for (auto cur : frontier)
                {
                    for (auto dir : directions)
                    {
                        if (maze[cur - dir] == Wall)
                        {
                            continue;
                        }
                        if (individualDistances[cur - dir] <= depth)
                        {
                            continue;
                        }
                        individualDistances[cur - dir] = depth;
                        nextFrontier.push_back(cur - dir);
                    }
                }
                std::swap(frontier, nextFrontier);
                nextFrontier.clear();
            }
        }
    }

    [[nodiscard]] auto totalIndividual() const
    {
        return rg::fold_left(
            findAllIndices(maze, Robot) |
                vw::transform([&](auto coord) { return individualDistances[coord]; }),
            0L, plus);
    }

    [[nodiscard]] auto h(const CoordList& coords) const
    {
        return rg::max(coords |
                       vw::transform([&](auto coord) { return individualDistances[coord]; }));
    }

    [[nodiscard]] auto moveForward(Direction dir) const
    {
        return [this, dir](Coord coord) -> Coord
        {
            auto nextCoord = coord + dir;
            return maze[nextCoord] != Wall ? nextCoord : coord;
        };
    }

    [[nodiscard]] auto nextCoords(const CoordList& coords) const
    {
        return directions |
               vw::transform(
                   [&](Direction dir) -> CoordList
                   { return vw::transform(coords, moveForward(dir)) | rg::to<CoordList>(); });
    }

    [[nodiscard]] auto search() const
    {
        constexpr auto first = [](const auto& pair) { return pair.first; };

        auto coords = findAllIndices(maze, Robot) | rg::to<CoordList>();
        auto g = DistanceMap{std::make_pair(coords, 0)};
        auto frontier = std::vector{std::make_pair(h(coords), coords)};

        while (!frontier.empty())
        {
            auto [f, cur] = frontier.front();
            rg::pop_heap(frontier, std::greater{}, first);
            frontier.pop_back();
            auto dist = g[cur];

            // h is only 0 when all robots are at the shelter, so we have a solution
            if (h(cur) == 0)
            {
                return dist;
            }

            // we found a better path to this node.  Lazy deletion
            if (f > dist + h(cur))
            {
                continue;
            }

            ++dist;
            for (const auto& next : nextCoords(cur))
            {
                auto [it, inserted] = g.try_emplace(next);
                auto& nextDist = it->second;
                if (inserted || dist < nextDist)
                {
                    nextDist = dist;
                    frontier.emplace_back(dist + h(next), next);
                    rg::push_heap(frontier, std::greater{}, first);
                }
            }
        }

        throw std::invalid_argument{"No solution"};
    }
};

auto solveMaze(const std::vector<std::string>& maze)
{
    auto solver = AStarSolver{maze};
    return Solution{solver.totalIndividual(), solver.search()};
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto maze = readAllLines(input);
    auto nonBlank = [](const auto& row) { return !row.empty(); };
    auto mazes =
        maze | vw::chunk_by([&](const auto&, const auto& second) { return nonBlank(second); }) |
        vw::transform([&](const auto& chunk) { return chunk | vw::filter(nonBlank) | toVec; }) |
        toVec;

    return rg::fold_left(mazes | vw::transform(solveMaze), Solution{1L, 1L}, [](auto acc, auto next)
                         { return Solution{acc.part1 * next.part1, acc.part2 * next.part2}; });
}
} // namespace aoc
