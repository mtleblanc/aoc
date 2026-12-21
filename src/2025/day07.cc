#include <cassert>
#include <ranges>
#include <string>
#include <vector>

#include "aoc.hh"
namespace aoc
{
constexpr size_t Y = 2025;
constexpr size_t D = 7;
using Solution = Solution_t<Y, D>;
namespace
{
ssize_t part1(const std::vector<std::string>& v)
{
    ssize_t splits{0};
    std::string oldRow{v[0]};
    for (const auto& cur : v | std::views::drop(1))
    {
        std::string newRow{cur};
        for (size_t x = 0; x < v[0].size(); x++)
        {
            if (oldRow[x] != 'S')
            {
                continue;
            }
            if (cur[x] == '.')
            {
                newRow[x] = 'S';
            }
            else
            {
                splits++;
                if (x > 0)
                {
                    newRow[x - 1] = 'S';
                }
                if (x < cur.size() - 1)
                {
                    newRow[x + 1] = 'S';
                }
            }
        }
        oldRow = std::move(newRow);
    }
    return splits;
}

ssize_t part2(const std::vector<std::string>& v)
{
    std::vector<ssize_t> oldRow(v[0].size());
    size_t start = v[0].find('S');
    oldRow[start] = 1;
    for (const auto& cur : v | std::views::drop(1))
    {
        std::vector<ssize_t> newRow(oldRow.size());
        for (size_t x = 0; x < v[0].size(); x++)
        {
            if (cur[x] == '.')
            {
                newRow[x] += oldRow[x];
            }
            else
            {
                if (x > 0)
                {
                    newRow[x - 1] += oldRow[x];
                }
                if (x < cur.size() - 1)
                {
                    newRow[x + 1] += oldRow[x];
                }
            }
        }
        oldRow = std::move(newRow);
    }
    ssize_t accum{0};
    for (auto v : oldRow)
    {
        accum += v;
    }
    return accum;
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto lines = readAllLines(input);
    return Solution{part1(lines), part2(lines)};
}
} // namespace aoc