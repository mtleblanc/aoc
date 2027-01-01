#include "aoc.hh"
#include "md5.hh"
#include "util.hh"
#include <algorithm>
#include <ranges>
#include <thread>

/* https://adventofcode.com/2015/day/4
 */
namespace aoc
{
constexpr size_t Y = 2015;
constexpr size_t D = 4;
using Solution = Solution_t<Y, D>;

namespace
{
// NOLINTNEXTLINE(*-magic-numbers)
using Md5Digest = std::array<uint8_t, 16>;

template <int N> bool hasStartingZeros(const Md5Digest& md5)
{
    if constexpr (N % 2 == 1)
    {
        constexpr uint8_t FirstDigit = 0xF0;
        if (md5[N / 2] & FirstDigit)
        {
            return false;
        }
    }
    auto view = md5 | vw::take(N / 2);
    return rg::all_of(view, [](auto c) { return c == 0; });
}

template <int N> std::optional<long> mineSlice(const std::string& prefix, ssize_t from, ssize_t count)
{
    constexpr auto Stride = 16;
    auto maxChars = 0;
    auto n = from + count;
    while (n)
    {
        // NOLINTNEXTLINE
        n /= 10;
        ++maxChars;
    }
    auto strings = std::array<std::string, Stride>{};
    auto hashes = std::array<Md5Digest, Stride>{};
    strings.fill(prefix);
    for (auto [i, str] : strings | vw::enumerate)
    {
        str.append(maxChars, 0);
    }
    auto stringViews = std::array<std::string_view, Stride>{};
    for (auto i = 0; i < Stride; ++i)
    {
        stringViews[i] = strings[i];
    }
    for (auto n = from; n < from + count; n += Stride)
    {
        for (auto [i, str] : strings | vw::enumerate)
        {
            auto res = std::to_chars(&str[prefix.size()], std::next(str.data(), isize(str)), n + i);
            if (res.ec != std::errc{})
            {
                throw std::logic_error{"std::to_chars failed"};
            }
            stringViews[i] = {str.data(), res.ptr};
        }
        md5SingleBlocks<Stride>(stringViews, hashes);
        auto it = rg::find_if(hashes, hasStartingZeros<N>);
        if (it != hashes.end())
        {
            return n + std::distance(hashes.begin(), it);
        }
    }
    return {};
}

template <int N, int BlockSize>
// NOLINTNEXTLINE (performance-unnecessary-value-param)
void mine(std::string prefix, std::atomic<ssize_t>& counter, std::atomic<ssize_t>& result)
{
    for (;;)
    {
        if (result.load() != 0)
        {
            break;
        }
        long from = counter.fetch_add(BlockSize);
        auto res = mineSlice<N>(prefix, from, BlockSize);
        if (res)
        {
            ssize_t prev{};
            do
            {
                prev = result.load();

                if (prev != 0 && prev < *res)
                {
                    return;
                }
            } while (!result.compare_exchange_weak(prev, *res));
        }
    }
}

template <int N> ssize_t parallelSolve(const std::string& prefix)
{
    constexpr int BlockSize = 10000;
    auto concur = std::thread::hardware_concurrency();
    std::vector<std::thread> miners;
    std::atomic<ssize_t> counter;
    std::atomic<ssize_t> result;
    for (auto _ : vw::iota(0UL, concur))
    {
        miners.emplace_back(mine<N, BlockSize>, prefix, std::ref(counter), std::ref(result));
    }
    for (auto& t : miners)
    {
        t.join();
    }
    return result.load();
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto prefix = std::string{trim(slurp(input))};
    constexpr ssize_t P1Zeros = 5;
    constexpr ssize_t P2Zeros = 6;
    // this recomputes the first p1 hashes, but p2 is significantly larger so the duplicate p1 is
    // minor
    auto p1 = parallelSolve<P1Zeros>(prefix);
    auto p2 = parallelSolve<P2Zeros>(prefix);
    return {p1, p2};
}
} // namespace aoc
