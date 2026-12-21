#include "aoc.hh"
#include "util.hh"
#include <algorithm>
#include <map>
#include <ranges>
#include <scn/scan.h>
#include <set>
#include <string_view>

/* https://adventofcode.com/2015/day/19
 */
namespace aoc
{
constexpr size_t Y = 2015;
constexpr size_t D = 19;
using Solution = Solution_t<Y, D>;

namespace
{
using std::string_view;

using Productions = std::multimap<std::string, std::string, std::less<>>;

auto part1(const Productions& productions, std::string_view target)
{
    std::set<std::string> seen;

    for (int i{}; i < isize(target); ++i)
    {
        auto search = std::string_view{&target[i], 1};
        auto ps = productions.equal_range(search);
        for (auto it = ps.first; it != ps.second; ++it)
        {
            std::string produced;
            produced.append(target.substr(0, i));
            produced.append(it->second);
            produced.append(target.substr(i + 1));
            seen.insert(std::move(produced));
        }
        if (i + 1 < isize(target))
        {
            auto search = std::string_view{&target[i], 2};
            auto ps = productions.equal_range(search);
            for (auto it = ps.first; it != ps.second; ++it)
            {
                std::string produced;
                produced.append(target.substr(0, i));
                ;
                produced.append(it->second);
                produced.append(target.substr(i + 2));
                seen.insert(std::move(produced));
            }
        }
    }
    return isize(seen);
}

struct EarleyState
{
    using Production = const std::pair<const std::string, std::string>;
    int origin{};
    Production* production;
    int progress{};
    int depth{1};

    auto operator<=>(const EarleyState& o) const
    {
        return std::tie(origin, production, progress) <=>
               std::tie(o.origin, o.production, o.progress);
    }

    bool operator==(const EarleyState& o) const
    {
        return (*this <=> o) == std::strong_ordering::equal;
    };

    [[nodiscard]] auto isComplete() const
    {
        return progress == isize(production->second);
    }
    [[nodiscard]] std::string next() const
    {
        return production->second.substr(progress, 1);
    }

    EarleyState(Production& production, int origin = 0, int progress = 0, int depth = 1)
        : origin{origin}, production{&production}, progress{progress}, depth{depth}
    {
    }

    EarleyState(Production* production, int origin = 0, int progress = 0, int depth = 1)
        : origin{origin}, production{production}, progress{progress}, depth{depth}
    {
    }

    [[nodiscard]] EarleyState scan(int d = 0) const
    {
        return EarleyState{production, origin, progress + 1, depth + d};
    }

    [[maybe_unused]] friend std::ostream& operator<<(std::ostream& os, const EarleyState& es)
    {
        std::string_view rhs = es.production->second;
        os << es.production->first << " -> " << rhs.substr(0, es.progress) << "*"
           << rhs.substr(es.progress) << " (" << es.origin << ") depth: " << es.depth;
        return os;
    }
};

struct EarleyParser
{
    const Productions* productions;
    std::string_view start;
    std::string_view target;
    std::vector<std::vector<EarleyState>> states;

    EarleyParser(const Productions& productions, std::string_view target, std::string_view start)
        : productions{&productions}, start{start}, target{target}, states(target.size() + 1)
    {
    }

    auto add(EarleyState state, int k)
    {
        if (std::ranges::contains(states[k], state))
        {
            return false;
        }
        states[k].push_back(state);
        // std::cout << state << std::endl;
        return true;
    };

    auto predict(EarleyState state, int k)
    {
        if (state.isComplete())
        {
            return;
        }
        auto n = state.next();
        auto predictions = productions->equal_range(n);
        for (auto it = predictions.first; it != predictions.second; ++it)
        {
            EarleyState predicted{*it, k};
            add(predicted, k);
        }
    };
    auto scan(auto state, int k)
    {
        if (state.isComplete())
        {
            return;
        }
        auto n = state.next();
        if (target[k] != n[0])
        {
            return;
        }
        auto scanned = state.scan();
        add(scanned, k + 1);
    };
    auto complete(auto state, int k)
    {
        if (!state.isComplete())
        {
            return;
        }
        auto n = state.production->first;
        for (int i{}; i < isize(states[state.origin]); ++i)
        {
            auto s = states[state.origin][i];
            if (s.isComplete())
            {
                continue;
            }
            if (s.next() != n)
            {
                continue;
            }
            auto completed = s.scan(state.depth);
            add(completed, k);
        }
    };

    bool parse()
    {
        auto initial = productions->equal_range(start);
        for (auto it = initial.first; it != initial.second; ++it)
        {
            auto state = EarleyState{*it};
            states[0].push_back(state);
        }

        for (auto [k, statesK] : vw::enumerate(states))
        {
            // can't be a range for, statesK changes size in body
            for (auto index = 0; index < isize(statesK); ++index)
            {
                // as above, copy since the below actions can resize statesK
                auto state = statesK[index];
                predict(state, narrow(k));
                if (k + 1 < isize(states))
                {
                    scan(state, narrow(k));
                }
                complete(state, narrow(k));
            }
        }
        return std::ranges::any_of(states.back(), [start = start](auto s)
                                   { return s.production->first == start && s.isComplete(); });
    }

    int depth()
    {
        auto parses =
            states.back() |
            std::views::filter([start = start](auto s)
                               { return s.production->first == start && s.isComplete(); });
        return parses.empty() ? 0 : std::ranges::min(parses, {}, &EarleyState::depth).depth;
    }
};

struct Lexer
{
    std::map<std::string, char> symbols;
    char next{};

    auto lex(std::string_view input)
    {
        assert(!input.empty());
        auto token = std::string{};
        if (input.size() < 2 || input[1] <= 'Z')
        {
            token = input.substr(0, 1);
        }
        else
        {
            token = input.substr(0, 2);
        }
        auto [it, inserted] = symbols.try_emplace(token);
        if (inserted)
        {
            it->second = next++;
        }
        return std::make_tuple(it->second, isize(token));
    }

    auto lexAll(std::string_view input)
    {
        auto ret = std::string{};
        while (!input.empty())
        {
            auto [c, consumed] = lex(input);
            ret.push_back(c);
            input.remove_prefix(consumed);
        }
        return ret;
    }
};

} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto lines = readAllLines(input);
    std::string_view target{lines.back()};
    auto toProduction = [](std::string s)
    {
        auto result = scn::scan<std::string, std::string>(s, "{} => {}");
        auto [a, b] = result->values();
        return std::pair{std::move(a), std::move(b)};
    };
    Productions productions;
    for (const auto& line :
         lines | std::views::take_while([](const auto& s) { return !s.empty(); }))
    {
        auto [a, b] = toProduction(line);
        productions.emplace(std::move(a), std::move(b));
    }

    Lexer lexer;
    auto lexedProductions = productions |
                            vw::transform(
                                [&](const auto& p)
                                {
                                    auto& [lhs, rhs] = p;
                                    auto l = lexer.lexAll(lhs);
                                    assert(l.size() == 1);
                                    auto r = lexer.lexAll(rhs);
                                    return std::make_tuple(l, r);
                                }) |
                            rg::to<Productions>();
    auto lexedTarget = lexer.lexAll(target);

    std::string start = std::string{lexer.symbols["e"]};
    EarleyParser parser{lexedProductions, lexedTarget, start};
    parser.parse();

    return {part1(productions, target), parser.depth()};
}
} // namespace aoc
