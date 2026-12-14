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
    auto exits()
    {
        return std::array{vw::all(leftExits), vw::all(rightExits), vw::all(upExits),
                          vw::all(downExits)} |
               vw::join;
    }
    Distances distances;

    auto neighbours(Coord coord)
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

    auto findMundaneExits(auto& map)
    {

        h = std::ssize(mundane);
        assert(h > 0);
        w = std::ssize(mundane.front());

        for (auto x = 0L; x < w; ++x)
        {
            if (mundane.front()[x] == '.')
            {
                map.upExits.emplace_back(0, x);
            }
            if (mundane.back()[x] == '.')
            {
                map.downExits.emplace_back(h - 1, x);
            }
        }

        for (auto y = 0L; y < h; ++y)
        {
            if (mundane[y].front() == '.')
            {
                map.leftExits.emplace_back(y, 0);
            }
            if (mundane[y].back() == '.')
            {
                map.rightExits.emplace_back(y, w - 1);
            }
        }
    }

    auto dfsFrom(Coord start)
    {
        auto frontier = std::vector{start};
        auto nextFrontier = decltype(frontier){};
        auto distances = std::vector<std::vector<long>>(
            h, std::vector<long>(w, std::numeric_limits<long>::max()));
        distances[start.first][start.second] = 0;
        auto depth = 0L;
        while (!frontier.empty())
        {
            ++depth;
            for (auto c : frontier)
            {
                for (auto d : DIRS4)
                {
                    auto n = c + d;
                    if (n.first < 0 || n.second < 0 || n.first >= h || n.second >= w ||
                        mundane[n.first][n.second] == '#')
                    {
                        continue;
                    }
                    auto& dr = distances[n.first][n.second];
                    if (dr > depth)
                    {
                        dr = depth;
                        nextFrontier.push_back(n);
                    }
                }
            }
            std::swap(frontier, nextFrontier);
            nextFrontier.clear();
        }
        return distances;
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
                auto d = distances[exit.first][exit.second];
                if (d < std::numeric_limits<long>::max())
                {
                    map.distances[{start, exit}] = d;
                }
            }
        }
        map.prune();
    }

    auto leftEdge()
    {
        return recursive | vw::transform([](const auto& row) { return row.front(); });
    }
    auto rightEdge()
    {
        return recursive | vw::transform([](const auto& row) { return row.back(); });
    }
    auto topEdge()
    {
        return recursive.front();
    }
    auto bottomEdge()
    {
        return recursive.back();
    }

    auto findRecursiveExits(const RoomList& rooms, int step, DistanceMap& map)
    {
        auto stepHeight = static_cast<long>(pow(static_cast<double>(h), step + 1));
        auto trailingEdge = stepHeight * h - 1;
        map.leftExits =
            leftEdge() | vw::enumerate |
            vw::transform(
                [&](auto p)
                {
                    auto [y, c] = p;
                    return rooms[c].distances[step].leftExits |
                           vw::transform([=](auto e)
                                         { return std::make_pair(e.first + y * stepHeight, 0L); });
                }) |
            vw::join | toVec;
        map.rightExits =
            rightEdge() | vw::enumerate |
            vw::transform(
                [&](auto p)
                {
                    auto [y, c] = p;
                    return rooms[c].distances[step].rightExits |
                           vw::transform(
                               [=](auto e)
                               { return std::make_pair(e.first + y * stepHeight, trailingEdge); });
                }) |
            vw::join | toVec;
        map.upExits =
            topEdge() | vw::enumerate |
            vw::transform(
                [&](auto p)
                {
                    auto [x, c] = p;
                    return rooms[c].distances[step].upExits |
                           vw::transform([=](auto e)
                                         { return std::make_pair(0L, x * stepHeight + e.second); });
                }) |
            vw::join | toVec;
        map.downExits =
            bottomEdge() | vw::enumerate |
            vw::transform(
                [&](auto p)
                {
                    auto [x, c] = p;
                    return rooms[c].distances[step].downExits |
                           vw::transform(
                               [=](auto e)
                               { return std::make_pair(trailingEdge, x * stepHeight + e.second); });
                }) |
            vw::join | toVec;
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
            auto recursiveRoom = rooms[recursive[recursiveY][recursiveX]];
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
        // const auto stepHeight = static_cast<long>(pow(static_cast<double>(h), step + 1));
        // auto frontier = std::vector{std::make_pair(0L, start)};
        // auto newDistances = std::map<Coord, long>{{start, 0L}};
        //
        // while (!frontier.empty())
        // {
        //     rg::pop_heap(frontier, std::greater<>{});
        //     auto [d, cur] = frontier.back();
        //     frontier.pop_back();
        //     auto previousGrid = recursive[cur.first / stepHeight][cur.second / stepHeight];
        //     auto previousCoords = std::make_pair(cur.first % stepHeight, cur.second %
        //     stepHeight); auto neighbours =
        //         rooms[previousGrid].distances[step].neighbours(previousCoords) | toVec;
        //     for (auto [pp, nd] : neighbours)
        //     {
        //         auto nc = pp.second - pp.first + cur;
        //         auto [it, inserted] = newDistances.try_emplace(nc, nd);
        //         if (inserted || it->second > nd)
        //         {
        //             it->second = nd;
        //             frontier.emplace_back(nd, nc);
        //             rg::push_heap(frontier, std::greater{});
        //         }
        //     }
        //     if (!neighbours.empty())
        //     {
        //         for (auto dir : DIRS4)
        //         {
        //             auto nc = cur + dir;
        //             if (nc.first < 0 || nc.first >= stepHeight * h || nc.second < 0 ||
        //                 nc.second >= stepHeight * h)
        //             {
        //                 continue;
        //             }
        //             auto nd = d + 1;
        //
        //             auto [it, inserted] = newDistances.try_emplace(nc, nd);
        //             if (inserted || it->second > nd)
        //             {
        //                 it->second = nd;
        //                 frontier.emplace_back(nd, nc);
        //                 rg::push_heap(frontier, std::greater{});
        //             }
        //         }
        //     }
        // }
        // return newDistances;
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
