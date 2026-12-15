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
using RoomList = std::array<Room, std::numeric_limits<char>::max()>;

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

    std::vector<Coord> exits_;
    Distances distances;

    auto clear()
    {
        exits_.clear();
        distances.clear();
    }

    [[nodiscard]] auto exits() const
    {
        return exits_;
    }

    [[nodiscard]] auto neighbours(Coord coord) const
    {
        return rg::subrange(distances.lower_bound(std::make_pair(coord, minCoord)),
                            distances.upper_bound(std::make_pair(coord, maxCoord)));
    }

    void prune()
    {
        auto hasDistance = vw::filter([&](Coord e) { return !neighbours(e).empty(); });
        exits_ = exits_ | hasDistance | toVec;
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
                    currentGraph.distances[{start, exit}] = it->second;
                }
            }
        }
        currentGraph.prune();
    }

    auto findMundaneExits() -> void;
    [[nodiscard]] auto dfsFrom(Coord start) const -> std::map<Coord, long>;

    auto mundaneStep()
    {
        findMundaneExits();
        populateDistances([&](auto coord) { return dfsFrom(coord); });
    }

    auto findRecursiveExits() -> void;
    [[nodiscard]] auto dijkstraFrom(Coord start) const -> std::map<Coord, long>;

    auto recursiveStep()
    {
        findRecursiveExits();
        populateDistances([&](auto coord) { return dijkstraFrom(coord); });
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

        auto& distances = top.currentGraph;
        auto leftExits =
            distances.exits() | vw::filter([](auto c) { return c.second == 0; }) | toVec;
        auto rightExits =
            distances.exits() |
            vw::filter([stepWidth = stepWidth](auto c) { return c.second == stepWidth - 1; }) |
            toVec;
        return rg::min(vw::cartesian_product(leftExits, rightExits) |
                       vw::transform(
                           [&](auto p)
                           {
                               auto [from, to] = p;
                               return distances.distances[{from, to}];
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
    interiorNodes = vw::cartesian_product(vw::iota(0L, width), vw::iota(0L, width)) |
                    vw::filter([&](auto p) { return mundaneCell(p) == '.'; }) |
                    vw::transform(toPair) | toVec;
    currentGraph.exits_ = interiorNodes | vw::filter(isEdge(width)) | toVec;
}

auto Room::findRecursiveExits() -> void
{
    auto stepHeight = solver->stepWidth;
    auto width = solver->width;
    interiorNodes = vw::cartesian_product(vw::iota(0L, width), vw::iota(0L, width)) |
                    vw::transform(
                        [&](auto p)
                        {
                            return solver->roomList[recursiveId(p)].recursiveGraph.exits() |
                                   vw::transform([=](auto q) { return q + stepHeight * p; });
                        }) |
                    vw::join | toVec;
    currentGraph.exits_ = interiorNodes | vw::filter(isEdge(stepHeight * width)) | toVec;
}

auto Room::dfsFrom(Coord start) const -> std::map<Coord, long>
{
    auto neighbours = [&](auto coord) -> std::map<Coord, long>
    {
        auto ret = std::map<Coord, long>{};
        for (auto c : DIRS4 | vw::transform([=](auto dir) { return coord + dir; }))
        {
            if (isInBounds(solver->width)(c) && mundaneCell(c) == '.')
            {
                ret[c] = 1;
            }
        }
        return ret;
    };
    return dijkstra(start, neighbours);
}

auto Room::dijkstraFrom(Coord start) const -> std::map<Coord, long>
{
    auto stepWidth = solver->stepWidth;
    auto width = solver->width;
    auto neighbours = [&, stepWidth, width](Coord coord)
    {
        auto ret = std::map<Coord, long>{};
        auto [y, x] = coord;
        auto recursiveY = y / stepWidth;
        auto recursiveX = x / stepWidth;
        if (std::min(recursiveX, recursiveY) < 0 || std::max(recursiveX, recursiveY) >= width)
        {
            return ret;
        }
        const auto& recursiveRoom = solver->roomList[recursive[recursiveY][recursiveX]];
        auto local = std::make_pair(y % stepWidth, x % stepWidth);
        auto neighbours = recursiveRoom.recursiveGraph.neighbours(local);
        if (neighbours.empty())
        {
            return ret;
        }
        for (auto [edge, length] : neighbours)
        {
            auto [from, to] = edge;
            ret[coord + to - from] = length;
        }
        if (local.first == 0 && coord.first != 0)
        {
            ret[{coord.first - 1, coord.second}] = 1;
        }
        if (local.second == 0 && coord.second != 0)
        {
            ret[{coord.first, coord.second - 1}] = 1;
        }
        if (local.first == stepWidth - 1 && recursiveY != width - 1)
        {
            ret[{coord.first + 1, coord.second}] = 1;
        }
        if (local.second == stepWidth - 1 && recursiveX != width - 1)
        {
            ret[{coord.first, coord.second + 1}] = 1;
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
        while (it != lines.end() && it->empty())
        {
            ++it;
        }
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
