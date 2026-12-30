#include "aoc.hh"
#include "graph.hh"
#include "hash.hh"
#include "util.hh"
#include <ranges>
#include <stdexcept>
#include <vector>

/* https://adventofcode.com/2016/day/17
 */
namespace aoc
{
constexpr size_t Y = 2016;
constexpr size_t D = 17;

template <> struct SolutionType<Y, D>
{
    using type = StringSolution;
};
using Solution = Solution_t<Y, D>;

namespace
{
constexpr auto GridSize = 4;

struct Path
{
    int x{};
    int y{};
    std::string path;

    [[nodiscard]] Path move(std::pair<int, int> dir, char dirLiteral) const
    {
        return Path{.x = x + dir.first, .y = y + dir.second, .path = path + dirLiteral};
    }

    [[nodiscard]] bool isValid() const
    {
        return x >= 0 && x < GridSize && y >= 0 && y < GridSize;
    }

    [[nodiscard]] bool atTarget() const
    {
        return x == GridSize - 1 && y == GridSize - 1;
    }
};

// Since the path taken affects the locks, we'll never hit the same state twice, but search() uses a map to skip seen
// states, so this fills that requirement while always indicating that a state is new
struct AlwaysUniqueMap
{
    explicit constexpr AlwaysUniqueMap(std::initializer_list<std::pair<Path, int>> /*unused*/) {}
    // NOLINTNEXTLINE
    auto try_emplace(const auto& /*unused*/, const auto& /*unused*/)
    {
        return std::make_tuple(static_cast<std::pair<Path, int>*>(nullptr), true);
    }
};

Solution bfs(const std::string& seed)
{
    constexpr std::array<std::pair<int, int>, 4> Dirs = {
        {/*UP*/ {0, -1}, /*DOWN*/ {0, 1}, /*LEFT*/ {-1, 0}, /*RIGHT*/ {1, 0}}};
    constexpr std::string_view DirLiterals = "UDLR";

    std::string shortest;
    size_t longest{};

    auto hasher = Hash::Hasher::md5Hasher();
    auto neighbours = [&](const Path& cur)
    {
        auto ret = std::vector<Path>{};
        if (cur.atTarget())
        {
            return ret;
        }
        auto hash = hasher(seed + cur.path);
        // NOLINTNEXTLINE(*-magic-numbers)
        std::array<int, 4> locks = {hash[0] >> 4, hash[0] & 0x0F, hash[1] >> 4, hash[1] & 0x0F};
        for (auto [dir, d, l] : std::views::zip(Dirs, DirLiterals, locks))
        {
            // NOLINTNEXTLINE(*-magic-numbers)
            if (l >= 0x0B)
            {
                auto next = cur.move(dir, d);
                if (next.isValid())
                {
                    ret.push_back(next);
                }
            }
        }
        return ret;
    };

    auto searchRange = search<Path, int, AlwaysUniqueMap>({}, neighbours);
    auto vaultAccesses = searchRange | vw::filter([](const auto& p) { return p.second.atTarget(); });
    auto it = vaultAccesses.begin();
    if (it == vaultAccesses.end())
    {
        throw std::invalid_argument{"No solution found"};
    }
    shortest = (*it).second.path;
    longest = (*it).first;
    while (++it != vaultAccesses.end())
    {
        longest = (*it).first;
    }

    return {shortest, std::to_string(longest)};
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    std::string seed;
    input >> seed;
    return bfs(seed);
}
} // namespace aoc
