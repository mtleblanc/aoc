#include "aoc.hh"

/* https://adventofcode.com/2026/day/12
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 12;
using Solution = Solution_t<YEAR, DAY>;

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    (void)input;
    return {};
}
} // namespace aoc
