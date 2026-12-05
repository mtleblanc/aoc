#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <cmath>
#include <functional>
#include <ranges>
#include <scn/ranges.h>
#include <scn/scan.h>
#include <set>
#include <stdexcept>

/* https://adventofcode.com/2026/day/5
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 5;
using Solution = Solution_t<YEAR, DAY>;

namespace
{

constexpr auto DECIMAL = 10;
constexpr auto OCTAL = 8;
constexpr auto MAX_VAL = 9999;

struct Op
{
    enum class Type
    {
        DIGIT,
        MUL,
        DIV,
        REPLACE,
        OCT,
    };
    Type type{};
    int a{};
    int b{};
    constexpr auto operator()(int v) const
    {
        using enum Type;
        switch (type)
        {
        case (DIGIT):
            return v * DECIMAL + a;
        case (MUL):
            return v * a;
        case (DIV):
            return v / a;
        case (REPLACE):
        {
            auto place = 1;
            auto ret = 0;
            do
            {
                auto d = v % DECIMAL;
                if (d == a)
                {
                    d = b;
                }
                ret += d * place;
                place *= DECIMAL;
                v /= DECIMAL;
            } while (v);
            return ret;
        }
        case (OCT):
        {

            auto place = 1;
            auto ret = 0;
            while (v)
            {
                ret += (v % OCTAL) * place;
                place *= DECIMAL;
                v /= OCTAL;
            }
            return ret;
        }
        }
        std::unreachable();
    }
};

auto parseButtons(std::string_view input)
{
    using enum Op::Type;
    auto ops = std::vector<Op>{};
    auto remaining = scn::ranges::subrange(input);
    while (!remaining.empty())
    {
        if (auto res = scn::scan<int>(remaining, "[{}] "))
        {
            ops.emplace_back(DIGIT, res->value());
            remaining = res->range();
        }
        else if (auto res = scn::scan<int>(remaining, "[*{}] "))
        {
            ops.emplace_back(MUL, res->value());
            remaining = res->range();
        }
        else if (auto res = scn::scan<int>(remaining, "[/{}] "))
        {
            ops.emplace_back(DIV, res->value());
            remaining = res->range();
        }
        else if (auto res = scn::scan<int, int>(remaining, "[{}->{}] "))
        {
            auto [a, b] = res->values();
            ops.emplace_back(REPLACE, a, b);
            remaining = res->range();
        }
        else if (auto res = scn::scan<>(remaining, "[bksp] "))
        {
            ops.emplace_back(DIV, DECIMAL);
            remaining = res->range();
        }
        else if (auto res = scn::scan<>(remaining, "[oct] "))
        {
            ops.emplace_back(OCT);
            remaining = res->range();
        }
        else
        {
            throw std::invalid_argument{"Couldn't parse input"};
        }
    }
    return ops;
}
} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    auto ops = parseButtons(slurp(input));
    auto sol = Solution{};

    auto seen = std::set<int>{0};
    auto frontier = std::set<int>{0};
    auto iterCount = 0;
    while (!frontier.empty() || iterCount < 3)
    {
        frontier = std::views::cartesian_product(ops, frontier) |
                   std::views::transform(
                       [](const auto& tup)
                       {
                           auto&& [op, v] = tup;
                           return op(v);
                       }) |
                   std::views::filter([&](auto v) { return v <= MAX_VAL && !seen.contains(v); }) |
                   std::ranges::to<std::set>();

        seen.insert(frontier.begin(), frontier.end());
        if (++iterCount == 3)
        {
            // part1 doesn't have the MAX_VAL limitation, but on the given input it's not possible
            // to exceed it in 3 operations, so we can just grab part 1 while doing part 2
            sol.part1 = std::ranges::fold_left(seen, 0, plus);
        }
    }
    sol.part2 = std::ranges::fold_left(seen, 0, plus);
    return sol;
}
} // namespace aoc
