#include "aoc.hh"
#include "grid.hh"

/* https://adventofcode.com/2024/day/6
 */
namespace aoc
{
constexpr size_t YEAR = 2024;
constexpr size_t DAY = 6;

namespace
{
using States = std::vector<uint8_t>;

constexpr auto Border = '@';

struct Solver
{
    Grid grid_;
    std::array<int, 4> dirs_{};
    int guard_{};

    Solver(Grid grid) : grid_{std::move(grid)}
    {
        dirs_ = {-grid_.width(), 1, grid_.width(), -1};
        const auto it = grid_.indexOf('^');
        if (!it)
        {
            throw std::invalid_argument{"No guard found"};
        }
        guard_ = *it;
    }

    [[nodiscard]] auto nextDir(int dir) const
    {
        return (dir + 1) % isize(dirs_);
    }

    [[nodiscard]] auto step(int loc, int dir) const
    {
        auto ahead = loc + dirs_[dir];
        return grid_[ahead] == '#' ? std::make_tuple(loc, nextDir(dir))
                                   : std::make_tuple(ahead, dir);
    }

    auto runUntilLoopOrExit(States& states) const
    {
        auto dirBit = [](auto dir) { return 1 << dir; };
        auto set = [&](auto pos, auto dir) { states[pos] |= dirBit(dir); };
        auto test = [&](auto pos, auto dir) { return states[pos] & dirBit(dir); };

        auto dir = 0;
        auto pos = guard_;

        while (grid_[pos] != Border)
        {
            if (test(pos, dir))
            {
                return true;
            }
            set(pos, dir);
            std::tie(pos, dir) = step(pos, dir);
        }
        return false;
    }

    auto solve()
    {
        auto sol = Solution_t<YEAR, DAY>{};
        auto part1States = States(grid_.size());
        if (runUntilLoopOrExit(part1States))
        {
            throw std::invalid_argument{"Guard loops"};
        }

        auto part2States = States(grid_.size());
        for (auto [index, state] : part1States | vw::enumerate)
        {
            if (state == 0)
            {
                continue;
            }
            ++sol.part1;
            auto pos = narrow(index);
            if (pos == guard_)
            {
                continue;
            }
            assert(grid_[pos] == '.');
            grid_[pos] = '#';
            if (runUntilLoopOrExit(part2States))
            {
                ++sol.part2;
            }
            rg::fill(part2States, 0);
            grid_[pos] = '.';
        }
        return sol;
    }
};

} // namespace

template <> Solution_t<YEAR, DAY> solve<YEAR, DAY>(std::istream& input)
{
    return Solver{Grid{readAllLines(input), Border}}.solve();
}
} // namespace aoc
