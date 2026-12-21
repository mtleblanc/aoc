#include "aoc.hh"
#include <algorithm>
#include <ctre.hpp>
#include <iostream>
#include <map>
#include <ranges>

/* https://adventofcode.com/2016/day/4
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 4;
using Solution = Solution_t<Y, D>;

namespace
{
struct Room
{
    std::string name;
    int id{};
    std::string checksum;

    [[nodiscard]] bool isValid() const
    {
        constexpr int CHECKSUM_LENGTH = 5;
        if (checksum.size() != CHECKSUM_LENGTH)
        {
            return false;
        }

        std::map<char, int> counts;
        std::ranges::for_each(name | std::views::filter([](auto c) { return c != '-'; }),
                              [&counts](auto c) { counts[c]++; });
        auto revPair = [](auto p)
        {
            auto [c, n] = p;
            return std::make_pair(-n, c);
        };
        auto v = std::ranges::to<std::vector>(counts | std::views::transform(revPair));
        std::ranges::partial_sort(v, v.begin() + CHECKSUM_LENGTH);
        auto expectedView = v | std::views::take(CHECKSUM_LENGTH) |
                            std::views::transform(&std::pair<int, char>::second);
        auto expected = std::ranges::to<std::string>(expectedView);
        return expected == checksum;
    }

    [[nodiscard]] std::string decrypt() const
    {
        // assumes input is only [a-z\-]
        auto decryptLetter = [this](auto c) -> char
        {
            if (c == '-')
            {
                return ' ';
            }
            constexpr int PERIOD = 26;
            return (c - 'a' + this->id) % PERIOD + 'a';
        };
        return std::ranges::to<std::string>(name | std::views::transform(decryptLetter));
    }
};

[[maybe_unused]] std::istream& operator>>(std::istream& is, Room& r)
{
    static constexpr auto PAT = ctll::fixed_string(R"(([a-z\-]+)-(\d+)\[([a-z]+)\])");

    std::string line;
    if (!std::getline(is, line))
    {
        is.setstate(std::ios_base::failbit);
        return is;
    }
    if (auto m = ctre::match<PAT>(line))
    {
        r.name = m.get<1>();
        r.id = m.get<2>().to_number();
        r.checksum = m.get<3>();
    }
    return is;
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto rooms = readAll<Room>(input);
    auto valid = rooms | std::views::filter(&Room::isValid);
    auto part1 = std::ranges::fold_left(valid | std::views::transform(&Room::id), 0, std::plus<>());
    const std::string target = "northpole object storage";
    auto part2 = std::ranges::find(valid, target, &Room::decrypt)->id;
    return {part1, part2};
}
} // namespace aoc
