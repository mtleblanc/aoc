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
using Range = std::pair<long, long>;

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

    [[nodiscard]] auto stepForwards(long acc) const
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

    [[nodiscard]] auto stepBackwards(Range range) const -> InPlaceVector<Range, 2>
    {
        auto [min, max] = range;
        assert(max >= min);

        auto pMin = subtract ? constant - max : min - constant;
        auto pMax = subtract ? constant - min : max - constant;

        auto ret = InPlaceVector<Range, 2>{};

        using enum ConditionalType;
        switch (conditionalType)
        {
        case Less:
            pMax = std::min(pMax, conditional - 1);
            min = std::max(min, conditional);
            break;
        case Greater:
            pMin = std::max(pMin, conditional + 1);
            max = std::min(max, conditional);
            break;
        case NoCondition:
            break;
        }
        if (min <= max && conditionalType != NoCondition)
        {
            ret.push_back({min, max});
        }
        if (pMin <= pMax)
        {
            ret.push_back({pMin, pMax});
        }

        // merge abutting ranges, this is usually the case on the input, which keeps the number of
        // ranges manageable.
        // ranges cannot overlap, that would say that a value both satisfied (to be included in
        // [pMin, pMax]) and didn't satisfy (to be included in [min, max]) the conditional
        if (ret.size() == 2)
        {
            if (ret[0].first > ret[1].first)
            {
                std::swap(ret[0], ret[1]);
            }
            if (ret[1].first <= ret[0].second + 1)
            {
                ret[0].second = ret[1].second;
                ret.pop_back();
            }
        }

        return ret;
    }

    static Instruction fromLine(std::string_view line)
    {
        auto parseMatch = [](const auto& match)
        {
            auto instr = Instruction{.constant = toNum<long>(match.template get<1>().to_view())};
            if (auto g = match.template get<3>(); g.size() > 0)
            {
                instr.conditional = toNum<long>(g.to_view());
                instr.conditionalType = *match.template get<2>().begin() == '<'
                                            ? ConditionalType::Less
                                            : ConditionalType::Greater;
            }
            return instr;
        };
        if (auto m = ctre::match<R"(acc = acc \+ (-?\d+)(?: if acc ([<>]) (-?\d+))?)">(line))
        {
            return parseMatch(m);
        }
        if (auto m = ctre::match<R"(acc = (-?\d+) - acc(?: if acc ([<>]) (-?\d+))?)">(line))
        {
            auto instr = parseMatch(m);
            instr.subtract = true;
            return instr;
        }
        throw std::invalid_argument{"Could not parse input"};
    }
};
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    constexpr long Target = 2026;

    auto instructions = readAllLines(input) | vw::transform(Instruction::fromLine) | toVec;
    Solution sol;

    sol.part1 = rg::fold_left(instructions, Target, [](auto acc, const Instruction& next)
                              { return next.stepForwards(acc); });

    // Problem input is designed so that the possible set is often a contiguous range
    auto ranges = std::vector{std::make_pair(Target, Target)};
    auto nextRanges = decltype(ranges){};
    for (const auto& instr : instructions | vw::reverse)
    {
        // append range to reuse capacity and not reallocate each instruction
        nextRanges.append_range(
            ranges | vw::transform([&](Range range) { return instr.stepBackwards(range); }) |
            vw::join);
        std::swap(ranges, nextRanges);
        nextRanges.clear();
        // We could merge abutting ranges here, but on my input the merge in stepBackwards()
        // catches almost everything, only having 10% more ranges at the end of the run.  The
        // required sort and copy to eliminate them is 3x as long as the rest of the execution
        // ranges cannot overlap since the forward function has only one output, so disjoint stays
        // disjoint under preimage. Thus we don't have to worry about double counting by skipping
        // the merge here
    }

    auto rangeSize = [](Range r) { return r.second - r.first + 1; };
    sol.part2 = rg::fold_left(ranges | vw::transform(rangeSize), 0L, plus);

    return sol;
}
} // namespace aoc
