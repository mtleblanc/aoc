#include "aoc.hh"
#include "graph.hh"
#include "inplace_vector.hh"
#include "map.hh"
#include "util.hh"
#include <algorithm>
#include <array>
#include <cassert>
#include <functional>
#include <limits>
#include <ranges>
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
    using DistanceMap = std::unordered_map<CoordList, Distance>;

    std::string maze;
    int width;
    std::array<Direction, 4> directions;

    std::vector<Distance> individualDistances;

    AStarSolver(const std::vector<std::string>& mazeRows)
        : maze{std::from_range, mazeRows | vw::join}, width{static_cast<int>(mazeRows.front().size())},
          directions{1, -1, width, -width}, individualDistances(maze.size(), std::numeric_limits<Distance>::max())
    {
        // solution assumes, in addition to the below asserts, that all robots are isolated from
        // each other (problem text implies they may not be, but the input and examples satisfy
        // this) and that the boundary is all wall, so we can skip range checks
        assert(maze.size() <= static_cast<size_t>(std::numeric_limits<Coord>::max()));
        assert(rg::all_of(mazeRows, [&](const auto& row) { return row.size() == static_cast<size_t>(width); }));
        assert(static_cast<size_t>(rg::count(maze, Robot)) <= MaxRobots);
        fillHeuristic();
        assert(rg::all_of(findAllIndices(maze, Robot), [&](auto coord)
                          { return individualDistances[coord] < std::numeric_limits<Distance>::max(); }));
    }

    auto fillHeuristic() -> void
    {
        auto shelters =
            findAllIndices(maze, Shelter) | vw::transform([](auto index) { return static_cast<Coord>(index); });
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
        return rg::fold_left(findAllIndices(maze, Robot) |
                                 vw::transform([&](auto coord) { return individualDistances[coord]; }),
                             0L, plus);
    }

    [[nodiscard]] auto moveForward(Direction dir) const
    {
        return [this, dir](Coord coord) -> Coord
        {
            auto nextCoord = coord + dir;
            return maze[nextCoord] != Wall ? nextCoord : coord;
        };
    }

    [[nodiscard]] auto totalSimultaneous() const
    {
        auto h = [&](const CoordList& coords)
        { return rg::max(coords | vw::transform([&](auto coord) { return individualDistances[coord]; })); };

        auto nextCoords = [&](const CoordList& coords)
        {
            return directions |
                   vw::transform([&](auto dir)
                                 { return vw::transform(coords, moveForward(dir)) | rg::to<CoordList>(); });
        };

        auto proj = [](const auto& p) { return p.second; };

        auto start = findAllIndices(maze, Robot) | rg::to<CoordList>();

        constexpr auto EstimatedNodes = 1UZ << 17;
        auto aStar = search<CoordList, long, OpenAddressHashMap<CoordList, long, EstimatedNodes>>(start, nextCoords, h);
        // auto aStar = search<CoordList, long, DistanceMap>(start, nextCoords, h);
        auto target = rg::find_if(aStar.begin(), aStar.end(), [&](const auto& cs) { return h(cs) == 0; }, proj);
        if (target == aStar.end())
        {
            throw std::out_of_range{"No path to target"};
        }
        return (*target).first;
    }
};

auto solveMaze(const std::vector<std::string>& maze)
{
    auto solver = AStarSolver{maze};
    return Solution{solver.totalIndividual(), solver.totalSimultaneous()};
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto maze = readAllLines(input);
    auto nonBlank = [](const auto& row) { return !row.empty(); };
    auto mazes = maze | vw::chunk_by([&](const auto&, const auto& second) { return nonBlank(second); }) |
                 vw::transform([&](const auto& chunk) { return chunk | vw::filter(nonBlank) | toVec; }) | toVec;

    return rg::fold_left(mazes | vw::transform(solveMaze), Solution{1L, 1L},
                         [](auto acc, auto next) { return Solution{acc.part1 * next.part1, acc.part2 * next.part2}; });
}
} // namespace aoc
