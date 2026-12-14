#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <cassert>
#include <cmath>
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

struct DistanceMap
{
    static constexpr auto minCoord =
        std::make_pair(std::numeric_limits<long>::min(), std::numeric_limits<long>::min());
    static constexpr auto maxCoord =
        std::make_pair(std::numeric_limits<long>::max(), std::numeric_limits<long>::max());
    std::vector<Coord> leftExits;
    std::vector<Coord> rightExits;
    std::vector<Coord> upExits;
    std::vector<Coord> downExits;
    [[nodiscard]] auto exits() const
    {
        return std::array{vw::all(leftExits), vw::all(rightExits), vw::all(upExits),
                          vw::all(downExits)} |
               vw::join;
    }
    Distances distances;

    [[nodiscard]] auto neighbours(Coord coord) const
    {
        return rg::subrange(distances.lower_bound(std::make_pair(coord, minCoord)),
                            distances.upper_bound(std::make_pair(coord, maxCoord)));
    }

    void prune()
    {
        auto hasDistance = vw::filter([&](Coord e) { return !neighbours(e).empty(); });
        leftExits = leftExits | hasDistance | toVec;
        rightExits = rightExits | hasDistance | toVec;
        upExits = upExits | hasDistance | toVec;
        downExits = downExits | hasDistance | toVec;
    }
};

struct Room
{
    char id{};
    long h{};
    long w{};
    std::vector<std::string> recursive;
    std::vector<std::string> mundane;

    std::vector<DistanceMap> distances;

    auto recursiveId(auto p)
    {
        auto [y, x] = p;
        return recursive[y][x];
    }

    auto mundaneCell(auto p)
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

    auto findMundaneExits(auto& map)
    {

        h = std::ssize(mundane);
        assert(h > 0);
        w = std::ssize(mundane.front());
        auto trailingEdge = w - 1;

        auto nodes = vw::cartesian_product(vw::iota(0L, h), vw::iota(0L, w)) |
                     vw::filter([&](auto p) { return mundaneCell(p) == '.'; }) |
                     vw::transform(
                         [](auto p)
                         {
                             auto [y, x] = p;
                             return std::make_pair(y, x);
                         }) |
                     toVec;

        map.leftExits = nodes | vw::filter([](auto p) { return p.second == 0L; }) | toVec;
        map.rightExits =
            nodes | vw::filter([=](auto p) { return p.second == trailingEdge; }) | toVec;
        map.upExits = nodes | vw::filter([](auto p) { return p.first == 0L; }) | toVec;
        map.downExits = nodes | vw::filter([=](auto p) { return p.first == trailingEdge; }) | toVec;
    }

    auto dfsFrom(Coord start)
    {
        auto neighbours = [&](auto coord) -> std::map<Coord, long>
        {
            auto ret = std::map<Coord, long>{};
            for (auto c : DIRS4 | vw::transform([=](auto dir) { return coord + dir; }))
            {
                if (isInBounds(w)(c) && mundaneCell(c) == '.')
                {
                    ret[c] = 1;
                }
            }
            return ret;
        };
        return dijkstra(start, neighbours);
    }

    auto populateMundaneDistance()
    {
        assert(distances.empty());
        auto& map = distances.emplace_back();
        findMundaneExits(map);

        for (auto start : map.exits())
        {
            auto distances = dfsFrom(start);
            for (auto exit : map.exits())
            {
                if (exit == start)
                {
                    continue;
                }
                auto it = distances.find(exit);
                if (it != distances.end())
                {
                    map.distances[{start, exit}] = it->second;
                }
            }
        }
        map.prune();
    }

    auto findRecursiveExits(const RoomList& rooms, int step, DistanceMap& map)
    {
        auto stepHeight = h;
        for (auto s = step; s > 0; s--)
        {
            stepHeight *= h;
        }
        auto trailingEdge = stepHeight * h - 1;
        auto nodes = vw::cartesian_product(vw::iota(0L, h), vw::iota(0L, w)) |
                     vw::transform(
                         [&](auto p)
                         {
                             return rooms[recursiveId(p)].distances[step].exits() |
                                    vw::transform([=](auto q) { return q + stepHeight * p; });
                         }) |
                     vw::join | toVec;
        map.leftExits = nodes | vw::filter([](auto p) { return p.second == 0L; }) | toVec;
        map.rightExits =
            nodes | vw::filter([=](auto p) { return p.second == trailingEdge; }) | toVec;
        map.upExits = nodes | vw::filter([](auto p) { return p.first == 0L; }) | toVec;
        map.downExits = nodes | vw::filter([=](auto p) { return p.first == trailingEdge; }) | toVec;
    }

    [[nodiscard]] auto dijkstraFrom(Coord start, const RoomList& rooms, int step) const
    {
        const auto stepHeight = static_cast<long>(pow(static_cast<double>(h), step + 1));
        auto neighbours = [&](Coord coord)
        {
            auto ret = std::map<Coord, long>{};
            auto [y, x] = coord;
            auto recursiveY = y / stepHeight;
            auto recursiveX = x / stepHeight;
            if (std::min(recursiveX, recursiveY) < 0 || std::max(recursiveX, recursiveY) >= h)
            {
                return ret;
            }
            const auto& recursiveRoom = rooms[recursive[recursiveY][recursiveX]];
            auto local = std::make_pair(y % stepHeight, x % stepHeight);
            auto neighbours = recursiveRoom.distances[step].neighbours(local);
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
            if (local.first == stepHeight - 1 && recursiveY != h - 1)
            {
                ret[{coord.first + 1, coord.second}] = 1;
            }
            if (local.second == stepHeight - 1 && recursiveX != h - 1)
            {
                ret[{coord.first, coord.second + 1}] = 1;
            }
            return ret;
        };
        return dijkstra(start, neighbours);
    }

    auto buildRecursive(RoomList& rooms, int step)
    {
        assert(std::ssize(distances) == step + 1);
        auto& map = distances.emplace_back();
        findRecursiveExits(rooms, step, map);
        for (auto start : map.exits())
        {
            auto fromStart = dijkstraFrom(start, rooms, step);
            for (auto exit : map.exits())
            {
                if (exit == start)
                {
                    continue;
                }
                auto it = fromStart.find(exit);
                if (it != fromStart.end())
                {
                    map.distances[{start, exit}] = it->second;
                }
            }
        }
        map.prune();
    }
};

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

[[maybe_unused]] auto allLengthsSame(std::vector<std::string> Room::* mp,
                                     const std::vector<Room>& list)
{
    auto widths = list | vw::transform(mp) | vw::join | vw::transform(rg::size);
    auto heights = list | vw::transform(mp) | vw::transform(rg::size);
    return rg::adjacent_find(widths, rg::not_equal_to{}) == widths.end() &&
           rg::adjacent_find(heights, rg::not_equal_to{}) == heights.end();
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    constexpr auto Recursions = 8;
    auto lines = readAllLines(input);
    auto rooms = parse(lines);
    assert(rooms.size() > 0);
    assert(allLengthsSame(&Room::mundane, rooms));
    assert(allLengthsSame(&Room::recursive, rooms));
    [[maybe_unused]] auto h = rooms.front().mundane.front().size();
    assert(h == rooms.front().mundane.size());
    assert(h == rooms.front().recursive.size());
    assert(h == rooms.front().recursive.front().size());
    auto roomList = RoomList{};
    for (auto& r : rooms)
    {
        r.populateMundaneDistance();
        assert(r.id > 0);
        roomList[r.id] = std::move(r);
    }

    for (auto i = 0; i < Recursions; ++i)
    {
        for (auto& r : roomList)
        {
            if (r.id == 0)
            {
                continue;
            }
            r.buildRecursive(roomList, i);
        }
    }
    auto& top = roomList['T'];
    top.buildRecursive(roomList, Recursions);
    auto& distances = top.distances.back();
    auto part1 = rg::min(vw::cartesian_product(distances.leftExits, distances.rightExits) |
                         vw::transform(
                             [&](auto p)
                             {
                                 auto [from, to] = p;
                                 return distances.distances[{from, to}];
                             }));

    return {part1};
}
} // namespace aoc
