#include "aoc.hh"

/* https://adventofcode.com/2018/day/25
 */
namespace aoc
{
constexpr size_t Y = 2018;
constexpr size_t D = 25;
using Solution = Solution_t<Y, D>;

template <> Solution solve<Y, D>(std::istream& input)
{
    (void)input;
    return {};
}
} // namespace aoc
