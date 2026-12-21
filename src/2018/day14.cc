#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <ranges>

/* https://adventofcode.com/2018/day/14
 */
namespace aoc
{
constexpr size_t Y = 2018;
constexpr size_t D = 14;
using Solution = Solution_t<Y, D>;

namespace
{
constexpr auto B = 10;

class Scoreboard
{
    // NOLINTNEXTLINE(*-magic-numbers)
    std::vector<int> scoreboard{3, 7};
    int64_t elf1 = 0Z;
    int64_t elf2 = 1Z;

    auto makeRecipes()
    {
        auto nextScore = scoreboard[elf1] + scoreboard[elf2];
        if (nextScore >= B)
        {
            scoreboard.push_back(nextScore / B);
            nextScore -= B;
        }
        scoreboard.push_back(nextScore);
        elf1 = (elf1 + 1 + scoreboard[elf1]) % std::ssize(scoreboard);
        elf2 = (elf2 + 1 + scoreboard[elf2]) % std::ssize(scoreboard);
    }

  public:
    auto operator[](int index) -> int
    {
        while (std::ssize(scoreboard) <= index)
        {
            makeRecipes();
        }
        return scoreboard[index];
    }

    Scoreboard() = default;
    Scoreboard(const Scoreboard&) = delete;
    Scoreboard(Scoreboard&&) = default;
    Scoreboard& operator=(const Scoreboard&) = delete;
    Scoreboard& operator=(Scoreboard&&) = default;
    ~Scoreboard() = default;

    auto view()
    {
        return std::views::iota(0) | std::views::transform([this](auto n) { return (*this)[n]; });
    }
};

auto part1(auto practice, auto& scoreboard)
{
    static constexpr auto N = 10;
    auto v = scoreboard.view();
    auto resScores = v | std::views::drop(practice) | std::views::take(N);
    return std::ranges::fold_left(resScores, int64_t{0}, [](auto acc, auto n) { return B * acc + n; });
}

auto part2(const auto& target, auto& scoreboard)
{
    auto v = scoreboard.view();
    return std::ranges::search(v, target).begin() - v.begin();
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto target = std::string{};
    input >> target;
    auto practice = toNum(target);
    auto targetVec = std::ranges::to<std::vector>(target | std::views::transform([](auto c) { return c - '0'; }));
    auto scoreboard = Scoreboard{};
    return {part1(practice, scoreboard), part2(targetVec, scoreboard)};
}
} // namespace aoc
