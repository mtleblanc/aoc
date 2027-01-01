#include "aoc.hh"
#include "md5.hh"
#include "util.hh"
#include <algorithm>
#include <bitset>
#include <ranges>

/* https://adventofcode.com/2016/day/5
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 5;

template <> struct SolutionType<Y, D>
{
    using type = StringSolution;
};
using Solution = Solution_t<Y, D>;

namespace
{
// NOLINTNEXTLINE(*-magic-numbers)
using Md5Digest = std::array<uint8_t, 16>;
constexpr auto LeadingZeros = 5;

bool hasStartingZeros(const Md5Digest& md5)
{
    if constexpr (LeadingZeros % 2 == 1)
    {
        constexpr auto HighBits = 0xF0U;
        if (md5[LeadingZeros / 2] & HighBits)
        {
            return false;
        }
    }
    auto view = md5 | vw::take(LeadingZeros / 2);
    return rg::all_of(view, [](auto c) { return c == 0; });
}

Solution crack(const std::string& prefix)
{
    constexpr auto ChunkSize = 10240;
    constexpr int PasswordLen = 8;
    constexpr int Base = 16;
    constexpr auto nextDigits = [](auto& p) -> std::pair<int, int>
    {
        constexpr auto LowBits = 0x0FU;
        auto& [n, md5] = p;
        return std::make_pair(md5[LeadingZeros / 2] & LowBits, md5[LeadingZeros / 2 + 1] >> 4);
    };

    std::bitset<PasswordLen> seen;
    unsigned part1{};
    unsigned part2{};
    auto i = 0;

    for (auto n = 0L; !seen.all(); n += ChunkSize)
    {
        for (auto [d1, d2] : md5Mine(prefix, n, ChunkSize, [](const auto& md5) { return hasStartingZeros(md5); }) |
                                 vw::transform(nextDigits))
        {
            if (i++ < PasswordLen)
            {
                part1 = part1 * Base + d1;
            }

            if (d1 < PasswordLen && !seen[d1])
            {
                seen.set(d1);
                // d1 = 0 means shift 7 nibbles, d1 = 7 means shift 0
                part2 |= d2 << ((PasswordLen - 1 - d1) * 4);
            }
        }
    }
    return {toHex(part1), toHex(part2)};
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    std::string seed;
    input >> seed;
    return crack(seed);
}
} // namespace aoc
