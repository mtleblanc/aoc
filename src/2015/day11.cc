#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <cassert>

/* https://adventofcode.com/2015/day/11
 */
namespace aoc
{
constexpr size_t Y = 2015;
constexpr size_t D = 11;

template <> struct SolutionType<Y, D>
{
    using type = StringSolution;
};
using Solution = Solution_t<Y, D>;

namespace
{
auto isValid(std::string_view password)
{
    if (rg::any_of(password, [](auto c) { return c == 'i' || c == 'l' || c == 'o'; }))
    {
        return false;
    }
    const auto* it = rg::adjacent_find(password);
    if (it == password.end())
    {
        return false;
    }
    std::advance(it, 2);
    it = rg::adjacent_find(it, password.end());
    if (it == password.end())
    {
        return false;
    }

    auto count = 0;
    auto last = password.front();
    for (auto c : password)
    {
        if (c == last + 1)
        {
            if (++count == 3)
            {
                return true;
            }
        }
        else
        {
            count = 1;
        }
        last = c;
    }
    return false;
}

auto advance(std::string& password)
{
    for (auto i = password.length(); i-- > 0;)
    {
        if (++password[i] > 'z')
        {
            password[i] = 'a';
        }
        else
        {
            return;
        }
    }
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto part1 = std::string{trim(slurp(input))};
    while (!isValid(part1))
    {
        advance(part1);
    };
    auto part2 = part1;
    advance(part2);
    while (!isValid(part2))
    {
        advance(part2);
    };

    return {part1, part2};
}
} // namespace aoc
