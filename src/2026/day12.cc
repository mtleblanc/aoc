#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <cassert>
#include <functional>
#include <map>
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
using Distances = std::map<std::pair<Coord, Coord>, long>;
using RoomList = std::array<Room, static_cast<size_t>(std::numeric_limits<char>::max()) + 1>;

auto dijkstra(auto start, auto& neighbours)
{
    auto frontier = std::vector{std::make_pair(0L, start)};
    auto distances = std::map<Coord, long>{{start, 0}};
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
    static constexpr auto minCoord =
        std::make_pair(std::numeric_limits<long>::min(), std::numeric_limits<long>::min());
    static constexpr auto maxCoord =
        std::make_pair(std::numeric_limits<long>::max(), std::numeric_limits<long>::max());

    std::vector<Coord> exteriorNodes;
    Distances edges;

    auto clear()
    {
        exteriorNodes.clear();
        edges.clear();
    }

    [[nodiscard]] auto exits() const
    {
        return exteriorNodes;
    }

    [[nodiscard]] auto neighbours(Coord coord) const
    {
        return rg::subrange(edges.lower_bound(std::make_pair(coord, minCoord)),
                            edges.upper_bound(std::make_pair(coord, maxCoord)));
    }

    void prune()
    {
        std::erase_if(exteriorNodes, [&](Coord e) { return neighbours(e).empty(); });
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

    std::vector<Coord> interiorNodes;

    RecursiveSolver* solver;

    [[nodiscard]] auto recursiveId(auto p) const
    {
        auto [y, x] = p;
        return recursive[y][x];
    }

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
                    currentGraph.edges[{start, exit}] = it->second;
                }
            }
        }
        currentGraph.prune();
    }

    auto findMundaneExits() -> void;
    [[nodiscard]] auto mundaneDistances(Coord start) const -> std::map<Coord, long>;

    auto mundaneStep()
    {
        findMundaneExits();
        populateDistances([&](auto coord) { return mundaneDistances(coord); });
    }

    auto findRecursiveExits() -> void;
    [[nodiscard]] auto recursiveDistances(Coord start) const -> std::map<Coord, long>;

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

    [[nodiscard]] auto rooms()
    {
        return roomIds | vw::transform([&](auto c) -> auto& { return roomList[c]; });
    }

    [[nodiscard]] auto rooms() const
    {
        return roomIds | vw::transform([&](auto c) -> auto& { return roomList[c]; });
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
        auto rightExits =
            graph.exits() |
            vw::filter([stepWidth = stepWidth](auto c) { return c.second == stepWidth - 1; }) |
            toVec;
        if (leftExits.empty() || rightExits.empty())
        {
            throw std::invalid_argument{"No solution found"};
        }
        return rg::min(vw::cartesian_product(leftExits, rightExits) |
                       vw::transform(
                           [&](auto p)
                           {
                               auto [from, to] = p;
                               auto it = graph.edges.find({from, to});
                               if (it == graph.edges.end())
                               {
                                   return std::numeric_limits<long>::max();
                               }
                               return it->second;
                           }));
    }
};

auto Room::findMundaneExits() -> void
{
    auto toPair = [](auto p)
    {
        auto [y, x] = p;
        return std::make_pair(y, x);
    };
    auto width = solver->width;
    interiorNodes.assign_range(vw::cartesian_product(vw::iota(0L, width), vw::iota(0L, width)) |
                               vw::filter([&](auto p) { return mundaneCell(p) == '.'; }) |
                               vw::transform(toPair));
    rg::sort(interiorNodes);
    currentGraph.exteriorNodes.assign_range(interiorNodes | vw::filter(isEdge(width)));
}

auto Room::findRecursiveExits() -> void
{
    auto stepHeight = solver->stepWidth;
    auto width = solver->width;
    interiorNodes.assign_range(
        vw::cartesian_product(vw::iota(0L, width), vw::iota(0L, width)) |
        vw::transform(
            [&](auto p)
            {
                return solver->roomList[recursiveId(p)].recursiveGraph.exits() |
                       vw::transform([=](auto q) { return q + stepHeight * p; });
            }) |
        vw::join);
    rg::sort(interiorNodes);
    currentGraph.exteriorNodes.assign_range(interiorNodes | vw::filter(isEdge(stepHeight * width)));
}

auto Room::mundaneDistances(Coord start) const -> std::map<Coord, long>
{
    auto neighbours = [&](auto coord)
    {
        auto ret = std::vector<std::pair<Coord, long>>{};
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

auto Room::recursiveDistances(Coord start) const -> std::map<Coord, long>
{
    const auto stepWidth = solver->stepWidth;
    const auto width = solver->width;

    const auto reduce = [=](Coord c)
    {
        auto [y, x] = c;
        return std::make_tuple(Coord{y / stepWidth, x / stepWidth},
                               Coord{y % stepWidth, x % stepWidth});
    };

    auto neighbours = [&, width, reduce](Coord coord)
    {
        auto ret = std::vector<std::pair<Coord, long>>{};
        auto [recursiveRoomCoord, local] = reduce(coord);
        if (std::min(recursiveRoomCoord.first, recursiveRoomCoord.second) < 0 ||
            std::max(recursiveRoomCoord.first, recursiveRoomCoord.second) >= width)
        {
            return ret;
        }
        const auto& recursiveRoom = solver->roomList[recursiveId(recursiveRoomCoord)];
        auto neighbours = recursiveRoom.recursiveGraph.neighbours(local);

        for (auto [edge, length] : neighbours)
        {
            auto [from, to] = edge;
            auto global = coord + to - from;
            if (isEdge(width * stepWidth)(global))
            {
                ret.emplace_back(global, length);
                continue;
            }
            for (auto dir : DIRS4)
            {
                auto nextGrid = global + dir;
                if (auto it = rg::lower_bound(interiorNodes, nextGrid);
                    it != interiorNodes.end() && *it == nextGrid)
                {
                    ret.emplace_back(nextGrid, length + 1);
                }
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
