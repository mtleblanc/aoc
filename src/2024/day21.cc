#include "aoc.hh"

/* https://adventofcode.com/2024/day/21
 */
namespace aoc
{
constexpr size_t Y = 2024;
constexpr size_t D = 21;
using Solution = Solution_t<Y, D>;

template <> Solution solve<Y, D>(std::istream& input)
{
    (void)input;
    return {};
}
} // namespace aoc
