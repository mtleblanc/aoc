#include "aoc.hh"
#include "graph.hh"
#include "map.hh"
#include "util.hh"
#include <algorithm>
#include <cassert>
#include <ctre.hpp>
#include <ctre/wrapper.hpp>
#include <ranges>
#include <stdexcept>

/* https://adventofcode.com/2016/day/11
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 11;
using Solution = Solution_t<Y, D>;

namespace
{
constexpr auto Floors = 4;

template <int N> struct ArrayState : BytesHashable
{
    using Item = uint8_t;
    using Pair = uint16_t;
    static constexpr auto ItemCount = 2 * N + 1;
    // generator i at floors[2*i], chip at floors[2*i + 1], elevator at floors[2*N]
    std::array<Item, ItemCount> floors;

    constexpr bool operator==(const ArrayState<N>&) const = default;

    // problem doesn't care about types beyond which generator matches which chip, so sorting the (gen, chip) pairs
    // reduces the nodes A* expands from over 100k to less than 100 (thereby making this whole array packing over
    // engineered)
    auto canonicalize()
    {
        auto pairs = std::array<Pair, N>{};
        std::memcpy(pairs.data(), floors.data(), sizeof(pairs));
        std::ranges::sort(pairs);
        std::memcpy(floors.data(), pairs.data(), sizeof(pairs));
    }

    [[nodiscard]] auto itemsOnElevatorFloor(int startFrom = 0) const
    {
        return vw::iota(startFrom, ItemCount - 1) | vw::filter([&](auto i) { return floors[i] == elevator(); });
    }

    [[nodiscard]] constexpr Item& elevator()
    {
        return floors.back();
    }

    [[nodiscard]] constexpr const Item& elevator() const
    {
        return floors.back();
    }

    [[nodiscard]] constexpr Item& chip(int i)
    {
        return floors[2 * i + 1];
    }
    [[nodiscard]] constexpr const Item& chip(int i) const
    {
        return floors[2 * i + 1];
    }
    [[nodiscard]] constexpr Item& gen(int i)
    {
        return floors[2 * i];
    }
    [[nodiscard]] constexpr const Item& gen(int i) const
    {
        return floors[2 * i];
    }

    // A* heuristic.  Turns out to be exact on my starting input, but we don't rely on that
    [[nodiscard]] constexpr int h() const
    {
        auto elevatorNet = Floors - elevator();
        auto upwardNet = Floors * ItemCount - rg::fold_left(floors, 0, plus);
        // up - down = elevatorNet
        // upwardNet <= 3*up - 2*down
        // upwardNet - 2 * elevatorNet <= up
        // upwardNet - 3 * elevatorNet <= down
        // 2*upwardNet - 5*elevatorNet <= up + down
        // NOLINTNEXTLINE(*-magic-numbers)
        return std::max(0, 2 * upwardNet - 5 * elevatorNet);
    }

    [[nodiscard]] constexpr bool isDone() const
    {
        return rg::all_of(floors, [](auto f) { return f == Floors; });
    }

    [[nodiscard]] constexpr bool isValid() const
    {
        for (auto i : vw::iota(0, N))
        {
            if (chip(i) == gen(i))
            {
                continue;
            }
            for (auto j : vw::iota(0, N))
            {
                if (chip(i) == gen(j))
                {
                    return false;
                }
            }
        }
        return true;
    }

    [[nodiscard]] std::vector<ArrayState<N>> nextStates() const
    {
        std::vector<ArrayState<N>> nexts;
        for (auto dir : {-1, 1})
        {
            if ((dir == -1 && elevator() <= 1) || (dir == 1 && elevator() >= Floors))
            {
                continue;
            }
            for (auto idx : itemsOnElevatorFloor())
            {
                auto next = *this;
                next.floors[idx] += dir;
                next.elevator() += dir;
                if (next.isValid())
                {
                    nexts.push_back(next);
                }
                for (auto idx2 : itemsOnElevatorFloor(idx + 1))
                {
                    auto next2 = next;
                    next2.floors[idx2] += dir;
                    if (next2.isValid())
                    {
                        nexts.push_back(next2);
                    }
                }
            }
        }
        for (auto& state : nexts)
        {
            state.canonicalize();
        }
        return nexts;
    }
};

template <typename State> int solve(State s)
{
    s.canonicalize();
    auto astar = search<State, int, OpenAddressHashMap<State, int>>(
        s, [](const State& s) { return s.nextStates(); }, [](const State& s) { return s.h(); });
    auto it = rg::find_if(astar, [](const State& s) { return s.isDone(); }, project<1>);
    if (it == astar.end())
    {
        throw std::invalid_argument{"No solution found"};
    }
    return (*it).first;
}

template <int N> int arraySolve(const std::vector<uint8_t>& start)
{
    if (start.size() % 2 == 0)
    {
        throw std::invalid_argument("Malformed input, missing elevator?");
    }
    if (start.size() > 2 * N + 1)
    {
        throw std::invalid_argument("Unsupported number of chips");
    }
    if (start.size() == 2 * N + 1)
    {
        ArrayState<N> state{};
        rg::copy(start, state.floors.data());
        return solve(state);
    }
    return arraySolve<N - 1>(start);
}

template <> int arraySolve<0>(const std::vector<uint8_t>& /*unused*/)
{
    throw std::invalid_argument("Must be at least 1 type of chip");
}

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    constexpr int MAX_CHIPS = 10;
    const auto floorDescriptions = readAllLines(input);
    auto floors = std::vector<uint8_t>{};
    auto types = std::vector<std::string_view>{};
    for (auto [i, f] : floorDescriptions | vw::enumerate)
    {
        for (auto m : ctre::search_all<R"((\w*)-compatible|(\w*) generator)">(f))
        {
            auto type = std::string_view{};
            auto offset = 0;
            if (m.get<1>())
            {
                type = m.get<1>().view();
                offset = 1;
            }
            else
            {
                type = m.get<2>().view();
            }
            auto it = rg::find(types, type);
            auto index = std::distance(types.begin(), it);
            if (it == types.end())
            {
                types.push_back(type);
                floors.append_range(std::vector<uint8_t>{0, 0});
            }
            floors[index * 2 + offset] = i + 1;
        }
    }
    // elevator
    floors.push_back(1);
    auto part1 = arraySolve<MAX_CHIPS>(floors);
    // two new types.  technically this is inserted before the 1 for the elevator, but they're all the same value
    floors.append_range(std::vector<uint8_t>{1, 1, 1, 1});
    auto part2 = arraySolve<MAX_CHIPS>(floors);
    return {part1, part2};
}
} // namespace aoc
