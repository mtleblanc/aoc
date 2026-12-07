#include "aoc.hh"
#include "coords.hh"
#include "util.hh"
#include <algorithm>
#include <cassert>
#include <ctre.hpp>
#include <deque>
#include <format>
#include <ranges>
#include <string>

/* https://adventofcode.com/2026/day/6
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 6;
template <> struct SolutionType<YEAR, DAY>
{
    using type = StringSolution;
};
using Solution = Solution_t<YEAR, DAY>;

namespace
{

struct GivenLight
{
    int id;
    std::pair<int, int> coords;
};

struct Light
{
    std::optional<std::pair<int, int>> coords;
    std::vector<int> connections;
    std::optional<int> firstCornerDistance;
};

constexpr auto GivenLights =
    std::array<GivenLight, 3>{{{1, {47, 30}}, {2, {29, 59}}, {3, {56, 35}}}};
constexpr auto TargetLight = 2026;

auto parseConnection(std::string_view input, std::vector<Light>& connections)
{
    constexpr auto Pat = ctll::fixed_string(R"((\d+))");
    auto nums = ctre::search_all<Pat>(input);
    auto it = nums.begin();
    if (it == nums.end())
    {
        return;
    }
    auto read = [&]() { return (*it++).get<1>().to_number(); };
    auto atLeast = [&](int sz)
    {
        if (std::ssize(connections) < sz + 1)
        {
            connections.resize(sz + 1);
        }
    };
    auto head = read();
    atLeast(head);
    while (it != nums.end())
    {
        auto tail = read();
        atLeast(tail);
        connections[head].connections.push_back(tail);
        connections[tail].connections.push_back(head);
    }
}

constexpr auto operator*(int k, std::pair<int, int> v)
{
    return std::make_pair(k * v.first, k * v.second);
}

constexpr auto linearCombination(auto&& coeffs, auto&& vectors)
{
    using ret = decltype(coeffs.front() * vectors.front());
    return std::ranges::fold_left(std::views::zip(std::forward<decltype(coeffs)>(coeffs),
                                                  std::forward<decltype(vectors)>(vectors)) |
                                      std::views::transform(
                                          [](auto&& t)
                                          {
                                              auto&& [c, v] = t;
                                              return c * v;
                                          }),
                                  ret{}, [](auto l, auto r) { return l + r; });
}

constexpr auto cross(std::pair<int, int> lhs, std::pair<int, int> rhs)
{
    return lhs.first * rhs.second - lhs.second * rhs.first;
}

constexpr auto barycentric(auto&& coords, std::pair<int, int> p)
{
    if (coords.size() != 3)
    {
        throw std::invalid_argument{"Barycentric coordinates requires 3 points"};
    }
    auto u = coords[0];
    auto uv = coords[1] - u;
    auto uw = coords[2] - u;
    auto up = p - u;
    auto denom = cross(uv, uw);
    auto b = cross(up, uw);
    auto c = -cross(up, uv);
    auto a = denom - b - c;
    return std::array<int, 4>{a, b, c, denom};
}

constexpr auto byLevelBfs(std::span<Light> nodes, auto start, auto&& visit)
{
    auto frontier = std::vector{start};
    auto nextFrontier = decltype(frontier){};
    auto depth = 0;
    while (!frontier.empty())
    {
        depth++;
        for (auto l : frontier)
        {
            for (auto j : nodes[l].connections)
            {
                auto& node = nodes[j];
                if (visit(node, depth))
                {
                    nextFrontier.push_back(j);
                }
            }
        }
        std::swap(frontier, nextFrontier);
        nextFrontier.clear();
    }
}

constexpr auto populateCoordinates(std::vector<Light>& lights)
{
    const auto isCorner = [](const auto& l) { return l.connections.size() == 2; };
    auto cornerIt = std::ranges::find_if(lights, isCorner);
    assert(cornerIt != lights.end());
    cornerIt->firstCornerDistance.emplace();

    byLevelBfs(lights, std::distance(lights.begin(), cornerIt),
               [](auto& light, auto depth)
               {
                   if (light.firstCornerDistance)
                   {
                       return false;
                   }
                   light.firstCornerDistance = depth;
                   return true;
               });

    const auto distances =
        lights |
        std::views::transform([](const auto& l) { return l.firstCornerDistance.value_or(0); });
    const auto sideLength = std::ranges::max(distances) / 2;

    const auto isSecondCorner = [=](const auto& l)
    { return isCorner(l) && l.firstCornerDistance == sideLength; };
    cornerIt = std::ranges::find_if(std::next(cornerIt), lights.end(), isSecondCorner);
    assert(cornerIt != lights.end());
    // second corner at (0,0) simplifies other coordinate calculations.  first corner will end up at
    // (sideLength, 0)
    cornerIt->coords.emplace();

    byLevelBfs(lights, std::distance(lights.begin(), cornerIt),
               [=](auto& light, auto depth)
               {
                   if (light.coords)
                   {
                       return false;
                   }
                   auto y = (*light.firstCornerDistance + depth - sideLength) / 2;
                   light.coords = std::make_pair(depth - y, y);
                   return true;
               });

    return sideLength;
}

} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    const auto lines = readAllLines(input);
    auto sol = Solution{};
    auto lights = std::vector<Light>{};
    for (const auto& l : lines)
    {
        parseConnection(l, lights);
    }

    const auto sideLength = populateCoordinates(lights);

    const auto isCentre = [=](const auto& l)
    { return l.coords == std::make_pair(sideLength / 2, sideLength / 2); };

    sol.part1 =
        std::format("{}", std::distance(lights.begin(), std::ranges::find_if(lights, isCentre)));

    auto givenLightsLocalCoords =
        GivenLights | std::views::transform([&](const auto& l) { return *lights[l.id].coords; }) |
        toVec;
    auto targetLocalCoords = *lights[TargetLight].coords;

    auto b = barycentric(givenLightsLocalCoords, targetLocalCoords);
    auto denom = b[3];

    auto [xscaled, yscaled] = linearCombination(
        b, GivenLights | std::views::transform([](const auto& l) { return l.coords; }));
    assert(xscaled % denom == 0);
    assert(yscaled % denom == 0);
    sol.part2 = std::format("{},{}", xscaled / denom, yscaled / denom);

    return sol;
}
} // namespace aoc
