#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <scn/scan.h>
#include <stdexcept>

/* https://adventofcode.com/2024/day/7
 */
namespace aoc
{
constexpr size_t YEAR = 2024;
constexpr size_t DAY = 7;
template <> struct SolutionType<YEAR, DAY>
{
    using type = LongSolution;
};

namespace
{
struct Problem
{
    long target{};
    std::vector<long> inputs;

    constexpr Problem(std::string_view sv)
    {
        auto result = scn::scan<long>(sv, "{}:");
        if (!result)
        {
            throw std::invalid_argument{"Could not parse input"};
        }
        target = result->value();

        while ((result = scn::scan_value<long>(result->range())))
        {
            inputs.push_back(result->value());
        }
        if (result.error().code() != scn::scan_error::end_of_input)
        {
            throw std::invalid_argument{"Could not parse input"};
        }
    }

    [[nodiscard]] constexpr static auto concatenate(long v1, long v2)
    {
        constexpr auto Base = 10L;
        auto shifted = v1 * Base;
        auto quotient = v2;
        while (quotient >= Base)
        {
            shifted *= Base;
            quotient /= Base;
        }
        return shifted + v2;
    }

    template <bool AllowConcatenation> [[nodiscard]] constexpr auto isValid() const
    {
        if (inputs.empty())
        {
            return false;
        }
        auto accumulators = std::vector{inputs.front()};
        auto nextAccumulators = decltype(accumulators){};

        auto pushOrPrune = [&](auto val)
        {
            if (val <= target)
            {
                nextAccumulators.push_back(val);
            }
        };

        for (auto val : inputs | vw::drop(1))
        {
            for (auto acc : accumulators)
            {
                pushOrPrune(acc + val);
                pushOrPrune(acc * val);
                if constexpr (AllowConcatenation)
                {
                    pushOrPrune(concatenate(acc, val));
                }
            }
            std::swap(accumulators, nextAccumulators);
            nextAccumulators.clear();
        }
        return rg::contains(accumulators, target);
    }
};

template <bool AllowConcatenation = false> auto sumOfValid(const std::vector<Problem>& problems)
{
    return rg::fold_left(problems | vw::filter(&Problem::isValid<AllowConcatenation>) |
                             vw::transform(&Problem::target),
                         0L, plus);
}

} // namespace
template <> Solution_t<YEAR, DAY> solve<YEAR, DAY>(std::istream& input)
{
    const auto problems =
        readAllLines(input) | vw::transform([](const auto& line) { return Problem{line}; }) | toVec;
    return {sumOfValid(problems), sumOfValid<true>(problems)};
}
} // namespace aoc
