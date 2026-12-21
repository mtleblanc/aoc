
#include "aoc.hh"

/* https://adventofcode.com/2016/day/9
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 9;
using Solution = Solution_t<Y, D>;

namespace
{
Solution decompress(std::istream& input, int64_t limit = std::numeric_limits<int64_t>::max())
{
    Solution sz{};
    auto before = input.tellg();
    for (char c{}; input.tellg() - before < limit && input >> c;)
    {
        if (c != '(')
        {
            ++sz.part1;
            ++sz.part2;
            continue;
        }

        int64_t len{};
        int rep{};
        char c2{};
        if (!(input >> len >> c >> rep >> c2) || c != 'x' || c2 != ')')
        {
            throw std::invalid_argument("bad marker");
        }
        sz.part2 += rep * decompress(input, len).part2;
        sz.part1 += len * rep;
    }
    if (input.tellg() - before > limit)
    {
        throw std::invalid_argument("nested repeat overruns outer repeat length");
    }
    return sz;
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    return decompress(input);
}
} // namespace aoc
