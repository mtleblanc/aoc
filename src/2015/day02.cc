#include <algorithm>

#include "aoc.hh"

/* https://adventofcode.com/2015/day/2
 */
namespace aoc
{
constexpr size_t Y = 2015;
constexpr size_t D = 2;
using Solution = Solution_t<Y, D>;

template <> Solution solve<Y, D>(std::istream& input)
{
    char c{};
    ssize_t l{};
    ssize_t w{};
    ssize_t h{};
    ssize_t paper{};
    ssize_t ribbon{};
    while (input >> l >> c >> w >> c >> h)
    {
        auto longest = std::max({l, w, h});
        paper += 2 * (l * w + l * h + w * h) + l * w * h / longest;
        ribbon += l * w * h + 2 * (l + w + h - longest);
    }
    return {paper, ribbon};
}
} // namespace aoc
