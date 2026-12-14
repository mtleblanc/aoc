#include "aoc.hh"
#include "inplace_vector.hh"
#include "util.hh"
#include <algorithm>
#include <ctre.hpp>
#include <stdexcept>
#include <utility>

/* https://adventofcode.com/2026/day/11
 */
namespace aoc
{
constexpr size_t Y = 2026;
constexpr size_t D = 11;
using Solution = Solution_t<Y, D>;

namespace
{
struct Instruction
{
    enum class ConditionalType : uint8_t
    {
        NoCondition,
        Less,
        Greater
    };
    long constant{};
    long conditional{};
    bool subtract{};
    ConditionalType conditionalType{};

    [[nodiscard]] auto apply(long acc) const
    {
        if (!satisfiesConditional(acc))
        {
            return acc;
        }
        return constant + (subtract ? -acc : acc);
    }

    [[nodiscard]] auto satisfiesConditional(long acc) const -> bool
    {
        using enum ConditionalType;
        switch (conditionalType)
        {
        case NoCondition:
            return true;
        case Less:
            return acc < conditional;
        case Greater:
            return acc > conditional;
        }
        std::unreachable();
    }

    // Problem input is designed so that the possible set is often (always?) a contiguous range
    using Range = std::pair<long, long>;
    [[nodiscard]] auto reverse(Range range) const -> std::vector<std::pair<long, long>>
    {
        auto [min, max] = range;
        assert(max >= min);

        auto maxIn = satisfiesConditional(max);
        if (maxIn != satisfiesConditional(min))
        {
            auto split = maxIn ? conditional + 1 : conditional;
            auto ret = reverse({min, split - 1});
            ret.append_range(reverse({split, max}));
            return ret;
        }

        auto ret = std::vector<Range>{};
        // max and min guaranteed not to straddle condition now.  if they FAIL it, they are in the
        // preimage
        if (!maxIn)
        {
            ret.push_back(range);
        }

        auto pMin = subtract ? constant - max : min - constant;
        auto pMax = subtract ? constant - min : max - constant;

        if (conditionalType == ConditionalType::NoCondition)
        {
            return std::vector{std::make_pair(pMin, pMax)};
        }
        auto pMaxIn = satisfiesConditional(pMax);
        auto pMinIn = satisfiesConditional(pMin);
        if (!pMaxIn)
        {
            pMax = conditional - 1;
        }
        if (!pMinIn)
        {
            pMin = conditional + 1;
        }
        if (pMin <= pMax)
        {
            ret.emplace_back(pMin, pMax);
        }
        return ret;
    }

    static Instruction fromLine(std::string_view line)
    {
        if (auto m = ctre::match<R"(acc = acc \+ (-?\d+)(?: if acc ([<>]) (-?\d+))?)">(line))
        {
            auto ret = Instruction{.constant = toNum<long>(m.get<1>().to_view())};
            if (auto g = m.get<3>(); g.size() > 0)
            {
                ret.conditional = toNum<long>(g.to_view());
                ret.conditionalType =
                    *m.get<2>().begin() == '<' ? ConditionalType::Less : ConditionalType::Greater;
            }
            return ret;
        }
        if (auto m = ctre::match<R"(acc = (-?\d+) - acc(?: if acc ([<>]) (-?\d+))?)">(line))
        {
            auto ret = Instruction{.constant = toNum<long>(m.get<1>().to_view()), .subtract = true};
            if (auto g = m.get<3>(); g.size() > 0)
            {
                ret.conditional = toNum<long>(g.to_view());
                ret.conditionalType =
                    *m.get<2>().begin() == '<' ? ConditionalType::Less : ConditionalType::Greater;
            }
            return ret;
        }
        throw std::invalid_argument{"Could not parse input"};
    }
};
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto lines = readAllLines(input) | vw::transform(Instruction::fromLine) | toVec;
    constexpr long Target = 2026;
    auto part1 =
        rg::fold_left(lines, Target, [](auto acc, const auto& next) { return next.apply(acc); });
    auto ranges = std::vector{std::make_pair(Target, Target)};
    auto nextRanges = decltype(ranges){};
    for (const auto& instr : lines | vw::reverse)
    {
        nextRanges.append_range(
            ranges | vw::transform([&](auto acc) { return instr.reverse(acc); }) | vw::join);
        std::swap(ranges, nextRanges);
        nextRanges.clear();
        rg::sort(ranges);
        auto cur = ranges.front();
        for (auto p : ranges | vw::drop(1))
        {
            if (p.first <= cur.second + 1)
            {
                cur.second = std::max(p.second, cur.second);
            }
            else
            {
                nextRanges.push_back(cur);
                cur = p;
            }
        }
        nextRanges.push_back(cur);
        std::swap(ranges, nextRanges);
        nextRanges.clear();
    }

    auto part2 = rg::fold_left(
        ranges | vw::transform([](auto p) { return p.second - p.first + 1; }), 0L, plus);
    return {part1, part2};
}
} // namespace aoc
