#include "aoc.hh"
#include "matrix.hh"
#include "util.hh"
#include <cassert>
#include <ctre.hpp>
#include <map>

/* https://adventofcode.com/2026/day/7
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 7;
template <> struct SolutionType<YEAR, DAY>
{
    using type = StringSolution;
};
using Solution = Solution_t<YEAR, DAY>;

namespace
{
constexpr auto Given = ctll::fixed_string{R"((\w+) is at (\d+),(\d+))"};
constexpr auto Relative = ctll::fixed_string{R"((\w+) is \+?(-?\d+),\+?(-?\d+) from (\w+))"};
constexpr auto Between = ctll::fixed_string{R"((\w+) is between (\w+) and (\w+))"};

struct Constraint
{
    std::vector<std::pair<int, int>> coefficients;
    std::pair<int, int> result;
};

constexpr Constraint parseLine(std::string_view location, std::map<std::string, int>& names)
{
    auto indexFor = [&](const auto& name)
    {
        auto [it, _] = names.try_emplace(name, static_cast<int>(names.size()));
        return it->second;
    };
    // a = p
    if (auto m = ctre::match<Given>(location))
    {
        auto a = indexFor(m.get<1>().to_string());
        auto p = std::make_pair(m.get<2>().to_number(), m.get<3>().to_number());
        return {.coefficients = {{a, 1}}, .result = p};
    }
    // a - b = p
    if (auto m = ctre::match<Relative>(location))
    {
        auto a = indexFor(m.get<1>().to_string());
        auto b = indexFor(m.get<4>().to_string());
        auto p = std::make_pair(m.get<2>().to_number(), m.get<3>().to_number());
        return {.coefficients = {{a, 1}, {b, -1}}, .result = p};
    }
    // 2*a = b + c
    if (auto m = ctre::match<Between>(location))
    {
        auto a = indexFor(m.get<1>().to_string());
        auto b = indexFor(m.get<2>().to_string());
        auto c = indexFor(m.get<3>().to_string());
        return {.coefficients = {{a, 2}, {b, -1}, {c, -1}}, .result = {}};
    }
    throw std::invalid_argument{"Unrecognized input format"};
}

template <class... Ts> struct Overloaded : Ts...
{
    using Ts::operator()...;
};
} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    auto names = std::map<std::string, int>{};
    names["SHOVEL"] = 0;
    names["X"] = 1;
    auto constraints =
        readAllLines(input) |
        std::views::transform([&](const auto& line) { return parseLine(line, names); }) | toVec;

    auto variables = names.size();
    auto matrix = Matrix{constraints.size(), variables + 2};
    for (const auto& [r, l] : constraints | std::views::enumerate)
    {
        for (auto [c, v] : l.coefficients)
        {
            matrix(r, c) = v;
        }
        matrix(r, names.size()) = l.result.first;
        matrix(r, names.size() + 1) = l.result.second;
    }
    matrix.rowReduce();

    // just blindly assuming that shovel and x solve, and since they were assigned names 0 and 1
    // they are the first two rows

    return {std::format("{},{}", matrix(0, variables), matrix(0, variables + 1)),
            std::format("{},{}", matrix(1, variables), matrix(1, variables + 1))};
}
} // namespace aoc
