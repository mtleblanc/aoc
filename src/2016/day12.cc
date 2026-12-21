#include "aoc.hh"
#include "assembunny.hh"

/* https://adventofcode.com/2016/day/12
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 12;
using Solution = Solution_t<Y, D>;

template <> Solution solve<Y, D>(std::istream& input)
{
    using namespace Assembunny;
    std::vector<Instruction> program;
    for (Instruction ci; input >> ci;)
    {
        program.push_back(ci);
    }

    Machine cm{program};
    cm.run();
    auto part1 = cm.a;
    cm.reset(0, 0, 1, 0);
    cm.run();

    return {part1, cm.a};
}
} // namespace aoc
