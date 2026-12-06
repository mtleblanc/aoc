#include "aoc.hh"
#include <bitset>
#include <ranges>
#include <scn/ranges.h>
#include <scn/scan.h>
#include <stdexcept>
#include <utility>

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
constexpr auto PART1_PRESSES = 3;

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

    auto seen = std::bitset<MAX_VAL + 1>{};
    seen.set(0);
    auto frontier = std::vector<int>{0};
    auto total = 0;

    // for part 1, there isn't a MAX_VAL limitation, but the input does not allow reaching
    // it in 3 iterations, so we can get part 1 on the way to part 2, as long as we keep track of
    // the depth.  We could do a bfs using a deque and mark the start of each level, but it's
    // simpler just to build a new frontier in levels
    auto nextFrontier = std::vector<int>{};
    auto iterations = 0;
    while (!frontier.empty() || iterations < PART1_PRESSES)
    {
        for (auto val : frontier)
        {
            for (const auto& op : ops)
            {
                auto nextVal = op(val);
                if (nextVal > MAX_VAL || seen.test(nextVal))
                {
                    continue;
                }
                seen.set(nextVal);
                total += nextVal;
                nextFrontier.push_back(nextVal);
            }
        }
        std::swap(nextFrontier, frontier);
        nextFrontier.clear();
        if (++iterations == PART1_PRESSES)
        {
            sol.part1 = total;
        }
    }
    sol.part2 = total;
    return sol;
}
} // namespace aoc
