#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <ranges>

/* https://adventofcode.com/2026/day/4
 */
namespace aoc
{
constexpr size_t YEAR = 2026;
constexpr size_t DAY = 4;
using Solution = Solution_t<YEAR, DAY>;
namespace
{

constexpr auto isValidLengthFor(std::string_view code)
{
    using namespace std::views;
    return [=](auto len)
    {
        auto nonWildsInStride = [=](auto offset)
        { return code | drop(offset) | stride(len) | filter([](auto c) { return c != '?'; }); };

        auto allSame = [](auto cs)
        { return std::ranges::adjacent_find(cs, std::ranges::not_equal_to{}) == cs.end(); };

        return std::ranges::all_of(iota(0, len) | transform(nonWildsInStride), allSame);
    };
}

constexpr auto minCode(std::string_view code) -> int
{
    // isValidLengthFor(code)(code.size()) == true, so we can unconditionally dereference - in fact
    // *iota(1,n).end() is well defined and equal to n, so we could remove the +1 and save the check
    // there, but the savings are minimal and dereferencing end() is fragile and bad practice
    return *std::ranges::find_if(std::views::iota(1, static_cast<int>(code.size()) + 1),
                                 isValidLengthFor(code));
}

} // namespace

template <> Solution solve<YEAR, DAY>(std::istream& input)
{
    auto barcodes = readAllLines(input);
    auto part1 = std::ranges::fold_left(barcodes | std::views::transform(minCode), 0, plus);
    auto bigBarcode = std::views::join(barcodes) | std::ranges::to<std::string>();

    return {part1, minCode(bigBarcode)};
}
} // namespace aoc
