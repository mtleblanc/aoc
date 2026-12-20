#include "algorithm"
#include "aoc.hh"
#include "util.hh"
#include <iostream>
#include <numeric>

/* https://adventofcode.com/2024/day/9
 */
namespace aoc
{
constexpr size_t YEAR = 2024;
constexpr size_t DAY = 9;
using Solution = Solution_t<YEAR, DAY>;

namespace
{
constexpr auto Base = 10;

constexpr auto triangular(auto n)
{
    return n * (n - 1) / 2;
}

auto part1(const std::vector<int>& blocks)
{
    auto lastTriangular = 0L;
    auto checksum = 0L;
    auto offset = 0L;
    auto advance = [&](auto fileId, auto cells)
    {
        offset += cells;
        auto t = triangular(offset);
        checksum += fileId * (t - lastTriangular);
        lastTriangular = t;
    };
    if (blocks.empty())
    {
        return 0L;
    }
    advance(0, blocks.front());
    auto left = 1;
    auto right = isize(blocks) - 1;
    if (blocks.size() % 2 == 0)
    {
        --right;
    }
    auto leftRem = blocks[left];
    auto rightRem = blocks[right];
    while (left < right)
    {
        auto toMove = std::min(leftRem, rightRem);
        advance(right / 2, toMove);
        leftRem -= toMove;
        rightRem -= toMove;
        if (leftRem == 0)
        {
            if (++left == right)
            {
                advance(right / 2, rightRem);
            }
            else
            {
                advance(left / 2, blocks[left]);
                leftRem = blocks[++left];
            }
        }
        if (rightRem == 0)
        {
            right -= 2;
            if (right > left)
            {
                rightRem = blocks[right];
            }
        }
    }
    return checksum;
}

auto part2(std::vector<int> blocks)
{
    auto fileChecksum = [](long fileId, long start, long length)
    { return fileId * (triangular(start + length) - triangular(start)); };

    if (blocks.size() % 2 == 0)
    {
        blocks.pop_back();
    }
    auto slots = std::array<int, Base>{};
    rg::fill(slots, 1);
    auto offsets = decltype(blocks)(blocks.size() + 1);
    std::partial_sum(blocks.begin(), blocks.end(), std::next(offsets.begin()));

    //     auto moveBackToSlot [&](auto slot) {
    // auto length = blocks.back();
    //         blocks[slot] -= length;
    //         assert(blocks[slot] >= 0);
    //
    //     };

    auto checksum = 0L;
    while (!blocks.empty())
    {
        auto fileId = isize(blocks) / 2;
        auto length = blocks.back();
        auto& slot = slots[length];
        while (slot < isize(blocks))
        {
            if (blocks[slot] >= length)
            {
                blocks[slot] -= length;
                checksum += fileChecksum(fileId, offsets[slot], length);
                offsets[slot] += length;
                goto found;
            }
            slot += 2;
        }
        checksum += fileChecksum(fileId, offsets[blocks.size() - 1], length);
    found:;
        blocks.pop_back();
        if (!blocks.empty())
        {
            blocks.pop_back();
        }
    }
    return checksum;
}

} // namespace
template <> Solution_t<YEAR, DAY> solve<YEAR, DAY>(std::istream& input)
{
    auto blocks = trim(slurp(input)) | vw::transform([](auto c) { return c - '0'; }) | toVec;
    if (!rg::all_of(blocks, [](auto v) { return v >= 0 && v < Base; }))
    {
        throw std::invalid_argument{"Non digits in block list"};
    }

    auto sol = Solution{part1(blocks)};
    sol.part2 = part2(std::move(blocks));
    return sol;
}
} // namespace aoc
