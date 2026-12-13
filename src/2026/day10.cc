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

    std::string maze;
    int w;
    std::array<Direction, 4> directions;

    std::vector<Distance> individualDistances;

    AStarSolver(const std::vector<std::string>& mazeRows)
        : maze{std::from_range, mazeRows | vw::join}, w{static_cast<int>(mazeRows.front().size())},
          directions{1, -1, w, -w},
          individualDistances(maze.size(), std::numeric_limits<Distance>::max())
    {
        fillHeuristic();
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

    auto h(const CoordList& coords)
    {
        return rg::max(coords |
                       vw::transform([&](auto coord) { return individualDistances[coord]; }));
    }

    [[nodiscard]] auto moveForward(Direction dir) const
    {
        return [this, dir](Coord coord) -> Coord
        {
            auto nextCoord = coord + dir;
            return maze[nextCoord] != '#' ? nextCoord : coord;
        };
    }

    [[nodiscard]] auto nextCoords(const CoordList& coords) const
    {
        return directions |
               vw::transform(
                   [&](Direction dir) -> CoordList
                   { return vw::transform(coords, moveForward(dir)) | rg::to<CoordList>(); });
    }
    auto search()
    {
        constexpr auto first = [](const auto& pair) { return pair.first; };

        auto coords = findAllIndices(maze, Robot) | rg::to<CoordList>();
        auto g =
            std::unordered_map<CoordList, Distance, CoordList::Hasher>{std::make_pair(coords, 0)};
        auto frontier = std::vector{std::make_pair(h(coords), coords)};

        while (!frontier.empty())
        {
            auto [f, cur] = frontier.front();
            rg::pop_heap(frontier, std::greater{}, first);
            frontier.pop_back();
            // NB: h is only 0 when all robots are at the shelter
            if (h(cur) == 0)
            {
                return g[cur];
            }
            auto dist = static_cast<Distance>(g[cur] + 1);
            if (f > dist + h(cur))
            {
                continue;
            }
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

auto part2(const std::vector<std::string>& maze)
{
    auto solver = AStarSolver{maze};
    return solver.search();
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
