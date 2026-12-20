#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <array>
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

// Takes a copy so we can record partial moves in place.  Could skip and just maintain two locals but the bookkeeping is
// slightly more verbose and the copy is cheap
// Pre: blocks has odd length
auto part1(std::vector<int> blocks)
{
    auto position = 0L;
    auto checksum = 0L;
    auto prevTriangular = 0L;

    auto processPartial = [&](auto index, auto length)
    {
        position += length;
        auto t = triangular(position);
        checksum += (index / 2) * (t - prevTriangular);
        prevTriangular = t;
    };
    auto process = [&](auto index) { processPartial(index, blocks[index]); };

    process(0);

    // left points at free space, right points at files
    auto left = 1;
    auto right = isize(blocks) - 1;

    while (left < right)
    {
        // only update blocks we aren't immediately moving past.  All files right of right and all free chunks left of
        // left would be 0, but we don't need to actually track that since they are never read
        if (blocks[left] < blocks[right])
        {
            blocks[right] -= blocks[left];
            processPartial(right, blocks[left]);
            process(++left);
            ++left;
        }
        else
        {
            blocks[left] -= blocks[right];
            process(right);
            right -= 2;
        }
    }
    return checksum;
}

auto part2(std::vector<int> blocks)
{
    auto fileChecksum = [](long fileId, long start, long length)
    { return fileId * (triangular(start + length) - triangular(start)); };

    // Invariant: no empty space of size >= index exists left of slots[index]
    // Ensures O(N) as we, at worst, scan the list 9 times.  In practice, a complete rescan runs on my input in 2ms vs
    // 130us with this, so it's plenty fast either way, but it costs nothing to have
    auto slots = std::array<int, Base>{};
    rg::fill(slots, 1);

    auto positions = decltype(blocks)(blocks.size() + 1);
    std::partial_sum(blocks.begin(), blocks.end(), std::next(positions.begin()));

    auto checksum = 0L;

    auto move = [&](int fileId)
    {
        auto index = fileId * 2;
        auto length = blocks[index];
        auto& slot = slots[length];
        while (slot < index)
        {
            if (blocks[slot] >= length)
            {
                // reduce the space in the slot and update the slot's starting location, but we don't actually have to
                // move the file, which would always be an insert of 2 elements unless length == 0
                checksum += fileChecksum(fileId, positions[slot], length);
                blocks[slot] -= length;
                positions[slot] += length;
                return;
            }
            slot += 2;
        }
        // NB: file does not move left to fill the empty space before it, unless it fit, which would have been caught in
        // the slot scan
        checksum += fileChecksum(fileId, positions[index], length);
    };

    auto fileCount = isize(blocks) / 2;
    rg::for_each(vw::iota(0, fileCount + 1) | vw::reverse, move);

    return checksum;
}

} // namespace
template <> Solution_t<YEAR, DAY> solve<YEAR, DAY>(std::istream& input)
{
    auto blocks = trim(slurp(input)) | vw::transform([](auto c) { return c - '0'; }) | toVec;
    if (blocks.empty())
    {
        throw std::invalid_argument{"Empty input"};
    }
    if (!rg::all_of(blocks, [](auto v) { return v >= 0 && v < Base; }))
    {
        throw std::invalid_argument{"Non digits in block list"};
    }

    if (blocks.size() % 2 == 0)
    {
        blocks.pop_back();
    }

    return {part1(blocks), part2(std::move(blocks))};
}
} // namespace aoc
