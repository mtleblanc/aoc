#include "aoc.hh"

/* https://adventofcode.com/2024/day/18
 */
namespace aoc
{
constexpr size_t Y = 2024;
constexpr size_t D = 18;
using Solution = Solution_t<Y, D>;

template <> Solution solve<Y, D>(std::istream& input)
{
    (void)input;
    return {};
}
} // namespace aoc
