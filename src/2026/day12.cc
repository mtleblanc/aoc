#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <cassert>
#include <flat_map>
#include <functional>
#include <stdexcept>

/* https://adventofcode.com/2026/day/12
 */
namespace aoc
{
constexpr size_t Y = 2026;
constexpr size_t D = 12;
using Solution = Solution_t<Y, D>;

namespace
{

struct Room;

using Coord = std::pair<long, long>;
using Neighbour = std::pair<Coord, long>;
using Edges = std::flat_map<Coord, std::vector<Neighbour>>;
using Distances = std::flat_map<Coord, long>;
using RoomList = std::array<Room, static_cast<size_t>(std::numeric_limits<char>::max()) + 1>;

auto dijkstra(auto start, auto& neighbours)
{
    auto frontier = std::vector{std::make_pair(0L, start)};
    auto distances = Distances{{start, 0L}};
    while (!frontier.empty())
    {
        rg::pop_heap(frontier, std::greater{});
        auto cur = std::move(frontier.back());
        frontier.pop_back();
        auto [dist, current] = cur;
        if (distances[current] < dist)
        {
            continue;
        }
        for (auto [neighbour, len] : neighbours(current))
        {
            auto [it, inserted] = distances.try_emplace(neighbour, dist + len);
            if (inserted || it->second > dist + len)
            {
                it->second = dist + len;
                frontier.emplace_back(dist + len, neighbour);
                rg::push_heap(frontier, std::greater{});
            }
        }
    }
    return distances;
}

struct Graph
{
    std::vector<Coord> exteriorNodes;
    Edges edges;

    auto clear()
    {
        exteriorNodes.clear();
        edges.clear();
    }

    [[nodiscard]] auto exits() const -> std::span<const Coord>
    {
        return exteriorNodes;
    }

    [[nodiscard]] auto edgesFrom(Coord coord) const -> std::span<const Neighbour>
    {
        auto it = edges.find(coord);
        if (it == edges.end())
        {
            return {};
        }
        return it->second;
    }

    void prune()
    {
        std::erase_if(exteriorNodes, [&](Coord e) { return edgesFrom(e).empty(); });
    }
};

struct RecursiveSolver;

struct Room
{
    char id{};
    std::vector<std::string> recursive;
    std::vector<std::string> mundane;

    Graph currentGraph;
    Graph recursiveGraph;

    RecursiveSolver* solver;

    [[nodiscard]] auto recursiveRoom(auto p) const -> Room&;
    [[nodiscard]] auto mundaneCell(auto p) const
    {
        auto [y, x] = p;
        return mundane[y][x];
    }

    static auto isEdge(long size)
    {
        return [=](auto c)
        { return std::max(c.first, c.second) == size - 1 || std::min(c.first, c.second) == 0; };
    }

    static auto edgeDirection(long size, Coord c)
    {
        auto edgeReduce = [=](long component)
        {
            if (component == 0)
            {
                return -1;
            }
            if (component == size - 1)
            {
                return 1;
            }
            return 0;
        };
        return Coord{edgeReduce(c.first), edgeReduce(c.second)};
    }

    static auto isInBounds(long size)
    {
        return [=](auto c)
        { return std::max(c.first, c.second) <= size - 1 && std::min(c.first, c.second) >= 0; };
    }

    auto populateDistances(auto&& distanceFromNodeFunction)
    {
        for (auto start : currentGraph.exits())
        {
            auto distances = distanceFromNodeFunction(start);
            for (auto exit : currentGraph.exits())
            {
                if (exit == start)
                {
                    continue;
                }
                auto it = distances.find(exit);
                if (it != distances.end())
                {
                    currentGraph.edges[start].emplace_back(exit, it->second);
                }
            }
        }
        currentGraph.prune();
    }

    auto findMundaneExits() -> void;
    [[nodiscard]] auto mundaneDistances(Coord start) const -> Distances;

    auto mundaneStep()
    {
        findMundaneExits();
        populateDistances([&](auto coord) { return mundaneDistances(coord); });
    }

    auto findRecursiveExits() -> void;
    [[nodiscard]] auto recursiveDistances(Coord start) const -> Distances;

    auto recursiveStep()
    {
        findRecursiveExits();
        populateDistances([&](auto coord) { return recursiveDistances(coord); });
    }
};

struct RecursiveSolver
{
    static constexpr auto Recursions = 8;

    RoomList roomList;
    std::vector<char> roomIds;
    long width{};
    long stepWidth{1L};
    std::vector<Coord> border;

    [[nodiscard]] auto rooms()
    {
        return roomIds | vw::transform([&](auto c) -> auto& { return roomList[c]; });
    }

    [[nodiscard]] auto rooms() const
    {
        return roomIds | vw::transform([&](auto c) -> auto& { return roomList[c]; });
    }

    auto setBorder()
    {
        border.assign_range(vw::iota(0L, width) |
                            vw::transform(
                                [width = width](auto i)
                                {
                                    return std::array{Coord{0, i}, Coord{i, 0}, Coord{width - 1, i},
                                                      Coord{i, width - 1}};
                                }) |
                            vw::join);
        rg::sort(border);
        auto excess = rg::unique(border);
        border.erase(excess.begin(), excess.end());
    }

    auto addRoom(Room room)
    {
        if (room.id < 0)
        {
            throw std::invalid_argument{"Negative (non-ascii) id for room"};
        }

        auto isRectangular = [](const auto& list)
        {
            auto v = list | vw::transform(rg::size);
            return rg::adjacent_find(v, rg::not_equal_to{}) == v.end();
        };
        if (!isRectangular(room.mundane) || !isRectangular(room.recursive))
        {
            throw std::invalid_argument{"Non-rectangular room"};
        }

        if (width == 0)
        {
            width = std::ssize(room.mundane);
            if (width == 0)
            {
                throw std::invalid_argument{"Empty mundane"};
            }
            setBorder();
        }

        if (std::ssize(room.mundane) != width || std::ssize(room.recursive) != width ||
            std::ssize(room.mundane.front()) != width ||
            std::ssize(room.recursive.front()) != width)
        {
            // we could handle non-square rectangular rooms if they all had the same dimensions, and
            // different dimensions on recursive and mundane, but the input has all squares so we
            // simplify by only tracking width
            throw std::invalid_argument{"Differing dimensions"};
        }

        room.solver = this;
        roomIds.push_back(room.id);
        roomList[room.id] = std::move(room);
    }

    auto nextStep()
    {
        for (auto& r : rooms())
        {
            std::swap(r.currentGraph, r.recursiveGraph);
            r.currentGraph.clear();
        }
        stepWidth *= width;
    }

    auto solve()
    {
        for (auto& r : rooms())
        {
            r.mundaneStep();
        }
        nextStep();

        for (auto i = 0; i < Recursions; ++i)
        {
            for (auto& r : rooms())
            {
                r.recursiveStep();
            }
            nextStep();
        }

        auto& top = roomList['T'];
        top.recursiveStep();
        stepWidth *= width;

        auto& graph = top.currentGraph;
        auto leftExits = graph.exits() | vw::filter([](auto c) { return c.second == 0; }) | toVec;
        auto isRightExit = [stepWidth = stepWidth](Coord c) { return c.second == stepWidth - 1; };
        auto leftToRightDistances =
            leftExits |
            vw::transform(
                [&](auto from)
                {
                    return graph.edges[from] |
                           vw::filter([=](auto p) { return isRightExit(p.first); }) | vw::values;
                }) |
            vw::join | toVec;
        if (leftToRightDistances.empty())
        {
            throw std::invalid_argument{"No solution found"};
        }

        return rg::min(leftToRightDistances);
    }
};

auto Room::recursiveRoom(auto p) const -> Room&
{
    auto [y, x] = p;
    return solver->roomList[recursive[y][x]];
}

auto Room::findMundaneExits() -> void
{
    currentGraph.exteriorNodes.assign_range(
        solver->border | vw::filter([&](auto c) { return mundaneCell(c) == '.'; }));
}

auto Room::findRecursiveExits() -> void
{
    auto stepWidth = solver->stepWidth;
    auto width = solver->width;
    auto allNodes = solver->border |
                    vw::transform(
                        [&](auto p)
                        {
                            return recursiveRoom(p).recursiveGraph.exits() |
                                   vw::transform([=](auto q) { return q + stepWidth * p; });
                        }) |
                    vw::join;
    currentGraph.exteriorNodes.assign_range(allNodes | vw::filter(isEdge(stepWidth * width)));
}

auto Room::mundaneDistances(Coord start) const -> Distances
{
    auto neighbours = [&](auto coord)
    {
        auto ret = std::vector<Neighbour>{};
        for (auto c : DIRS4 | vw::transform([=](auto dir) { return coord + dir; }))
        {
            if (isInBounds(solver->width)(c) && mundaneCell(c) == '.')
            {
                ret.emplace_back(c, 1);
            }
        }
        return ret;
    };
    return dijkstra(start, neighbours);
}

auto Room::recursiveDistances(Coord start) const -> Distances
{
    const auto stepWidth = solver->stepWidth;
    const auto width = solver->width;

    const auto reduce = [=](Coord c)
    {
        auto [y, x] = c;
        return std::make_tuple(Coord{y / stepWidth, x / stepWidth},
                               Coord{y % stepWidth, x % stepWidth});
    };

    auto neighbours = [&, width, reduce](Coord coord) -> auto
    {
        auto ret = std::vector<Neighbour>{};
        auto [recCoord, local] = reduce(coord);
        if (!isInBounds(width)(recCoord))
        {
            return ret;
        }
        for (auto [neighbour, length] : recursiveRoom(recCoord).recursiveGraph.edgesFrom(local))
        {
            auto global = coord + neighbour - local;
            // If the neighbour is on the edge of the current grid, keep it
            if (isEdge(width * stepWidth)(global))
            {
                ret.emplace_back(global, length);
                continue;
            }
            // Otherwise move directly to next grid
            // TODO: Since we filter out self from neighbours, this would miss neighbouring grid
            // steps if coord is in a corner - does not occur on our input
            // TODO: nextGrid is wrong when neighbour is a corner, will move diagonally instead of
            // both directions - does not occur on our input
            auto nextGrid = global + edgeDirection(stepWidth, neighbour);
            auto [nRecCoord, nLocal] = reduce(nextGrid);
            // since neighbour was not an edge, we don't need to bounds check nRecCoord here
            const auto& nextGridExits = recursiveRoom(nRecCoord).recursiveGraph.exits();
            // linear find, but on our input, nextGridExits are always 4 or less
            if (rg::find(nextGridExits, nLocal) != nextGridExits.end())
            {
                ret.emplace_back(nextGrid, length + 1);
            }
        }
        return ret;
    };
    return dijkstra(start, neighbours);
}

auto parse(auto& lines)
{
    constexpr auto IdIndex = 6UZ;
    auto ret = std::vector<Room>{};
    for (auto it = lines.begin(); it != lines.end();)
    {
        auto room = Room{};
        room.id = it->at(IdIndex);
        ++it;
        if (it == lines.end() || !it->empty())
        {
            throw std::invalid_argument{"Could not parse input"};
        }
        while (++it != lines.end())
        {
            if (it->empty())
            {
                break;
            }
            room.recursive.push_back(std::move(*it));
        }
        if (it == lines.end())
        {
            throw std::invalid_argument{"Could not parse input"};
        }
        while (++it != lines.end())
        {
            if (it->empty())
            {
                break;
            }
            room.mundane.push_back(std::move(*it));
        }
        ret.push_back(std::move(room));
        while (it != lines.end() && it->empty())
        {
            ++it;
        }
    }
    return ret;
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto lines = readAllLines(input);
    auto solver = RecursiveSolver{};
    rg::for_each(parse(lines), [&](auto& room) { solver.addRoom(std::move(room)); });
    return {solver.solve()};
}
} // namespace aoc
