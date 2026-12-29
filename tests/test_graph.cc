// NOLINTBEGIN
#include "graph.hh"
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <flat_map>

#include <limits>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace aoc;
namespace rg = std::ranges;
namespace vw = std::views;

namespace
{
// ---- Fixtures --------------------------------------------------------------------------------

// Grid of '.' (open) and '#' (wall); nodes are flat indices, unit-weight 4-neighbourhood.
struct Grid
{
    int w, h;
    std::string cells;

    auto neighbours() const
    {
        return [this](int i)
        {
            std::vector<int> out;
            const int x = i % w, y = i / w;
            for (auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}})
            {
                const int nx = x + dx, ny = y + dy;
                if (0 <= nx && nx < w && 0 <= ny && ny < h && cells[ny * w + nx] != '#')
                {
                    out.push_back(ny * w + nx);
                }
            }
            return out;
        };
    }
};

Grid randomGrid(std::mt19937& rng, int w, int h, double wallChance)
{
    std::bernoulli_distribution wall{wallChance};
    Grid g{w, h, std::string(w * h, '.')};
    for (auto& c : g.cells)
    {
        c = wall(rng) ? '#' : '.';
    }
    g.cells[0] = '.';
    return g;
}

using WEdge = std::pair<int, long>;
using WGraph = std::vector<std::vector<WEdge>>;

WGraph randomWeighted(std::mt19937& rng, int n, int edgesPerNode, long maxWeight)
{
    std::uniform_int_distribution<int> node{0, n - 1};
    std::uniform_int_distribution<long> weight{1, maxWeight};
    WGraph g(n);
    for (auto& adj : g)
    {
        for (int e = 0; e < edgesPerNode; ++e)
        {
            adj.emplace_back(node(rng), weight(rng));
        }
    }
    return g;
}

constexpr long Inf = std::numeric_limits<long>::max();

// Reference shortest paths: Bellman-Ford over an adjacency function, deliberately naive.
template <typename EdgesOf> std::vector<long> bellmanFord(int n, int start, EdgesOf edgesOf)
{
    std::vector<long> dist(n, Inf);
    dist[start] = 0;
    for (bool changed = true; changed;)
    {
        changed = false;
        for (int u = 0; u < n; ++u)
        {
            if (dist[u] == Inf)
            {
                continue;
            }
            for (auto [v, len] : edgesOf(u))
            {
                if (dist[u] + len < dist[v])
                {
                    dist[v] = dist[u] + len;
                    changed = true;
                }
            }
        }
    }
    return dist;
}

std::vector<long> gridReference(const Grid& g, int start)
{
    auto nb = g.neighbours();
    return bellmanFord(g.w * g.h, start,
                       [&](int u)
                       {
                           std::vector<WEdge> out;
                           for (int v : nb(u))
                           {
                               out.emplace_back(v, 1);
                           }
                           return out;
                       });
}

// Drains a search into (dist, node) pairs, copying nodes out.
template <typename R> auto collect(R&& r)
{
    std::vector<std::pair<long, int>> out;
    for (auto [d, n] : r)
    {
        out.emplace_back(d, n);
    }
    return out;
}

// Checks a drained search against reference distances: every reachable node yielded exactly once
// with its true distance, nothing unreachable yielded, distances non-decreasing if `ordered`.
void checkAgainst(const std::vector<std::pair<long, int>>& got, const std::vector<long>& ref, bool ordered = true)
{
    std::vector<int> seen(ref.size(), 0);
    long prev = 0;
    for (auto [d, n] : got)
    {
        REQUIRE(n >= 0);
        REQUIRE(n < static_cast<int>(ref.size()));
        CHECK(d == ref[n]);
        ++seen[n];
        if (ordered)
        {
            CHECK(d >= prev);
        }
        prev = d;
    }
    for (std::size_t n = 0; n < ref.size(); ++n)
    {
        CHECK(seen[n] == (ref[n] == Inf ? 0 : 1));
    }
}

// Two ways to ask for an unweighted search with no heuristic: leave the heuristic defaulted, or pass
// one that also returns zero. They must behave identically; which algorithm each one ends up using
// is the implementation's business, so tests are run over both instead of asserting on that.
struct DefaultHeuristic
{
};

struct ExplicitZero
{
    static constexpr int operator()(const auto& /*unused*/)
    {
        return 0;
    }
};

template <typename H, typename Node, typename Dist = long, typename Map = std::flat_map<Node, Dist>, typename NB>
auto searchWith(Node start, NB nb)
{
    if constexpr (std::same_as<H, DefaultHeuristic>)
    {
        return aoc::search<Node, Dist, Map>(std::move(start), std::move(nb));
    }
    else
    {
        return aoc::search<Node, Dist, Map>(std::move(start), std::move(nb), H{});
    }
}
} // namespace

// ---- Range / concept properties --------------------------------------------------------------

TEMPLATE_TEST_CASE("search: range concepts", "[graph]", DefaultHeuristic, ExplicitZero)
{
    auto s = searchWith<TestType>(0, [](int n) { return std::vector<int>{n + 1}; });
    using S = decltype(s);

    STATIC_CHECK(rg::input_range<S>);
    STATIC_CHECK_FALSE(rg::forward_range<S>);
    STATIC_CHECK_FALSE(rg::view<S>);
    STATIC_CHECK(rg::viewable_range<S&>);
    STATIC_CHECK(rg::viewable_range<S>);
    STATIC_CHECK(std::movable<S>);

    // lvalues are referenced, rvalues owned
    STATIC_CHECK(std::same_as<vw::all_t<S&>, rg::ref_view<S>>);
    STATIC_CHECK(std::same_as<vw::all_t<S>, rg::owning_view<S>>);

    // Same call shape gives the same type (no per-call default-argument lambda)
    auto nb = [](int n) { return std::vector<int>{n + 1}; };
    STATIC_CHECK(std::same_as<decltype(searchWith<TestType>(0, nb)), decltype(searchWith<TestType>(0, nb))>);
}

TEMPLATE_TEST_CASE("search: dereference does not expose a mutable node", "[graph]", DefaultHeuristic, ExplicitZero)
{
    auto s = searchWith<TestType>(0, [](int n) { return std::vector<int>{n + 1}; });
    using Ref = rg::range_reference_t<decltype(s)>;
    // Go through std::get rather than tuple_element so this works whether the reference type is a proxy prvalue
    // (pair<long, const Node&>) or a real reference (const pair<long, Node>&). Catches pair<long, Node&>.
    using NodeRef = decltype(std::get<1>(std::declval<Ref>()));
    using DistRef = decltype(std::get<0>(std::declval<Ref>()));
    // Runtime CHECK rather than STATIC_CHECK so a failure is reported, not a build break.
    CHECK(std::is_const_v<std::remove_reference_t<NodeRef>>);
    CHECK(std::same_as<std::remove_cvref_t<DistRef>, long>);
}

// ---- Basic behaviour -------------------------------------------------------------------------

TEMPLATE_TEST_CASE("search: start only", "[graph]", DefaultHeuristic, ExplicitZero)
{
    auto got = collect(searchWith<TestType>(7, [](int) { return std::vector<int>{}; }));
    REQUIRE(got == std::vector<std::pair<long, int>>{{0, 7}});
}

TEMPLATE_TEST_CASE("search: self loops and duplicate edges", "[graph]", DefaultHeuristic, ExplicitZero)
{
    auto got = collect(searchWith<TestType>(0,
                                            [](int n)
                                            {
                                                if (n >= 3)
                                                {
                                                    return std::vector<int>{n};
                                                }
                                                return std::vector<int>{n, n + 1, n + 1, n};
                                            }));
    REQUIRE(got == std::vector<std::pair<long, int>>{{0, 0}, {1, 1}, {2, 2}, {3, 3}});
}

TEMPLATE_TEST_CASE("search: cycle terminates and yields each node once", "[graph]", DefaultHeuristic, ExplicitZero)
{
    constexpr int N = 10;
    auto got = collect(searchWith<TestType>(0, [](int n) { return std::vector<int>{(n + 1) % N, (n + N - 1) % N}; }));
    std::vector<long> ref(N);
    for (int i = 0; i < N; ++i)
    {
        ref[i] = std::min(i, N - i);
    }
    checkAgainst(got, ref);
}

TEMPLATE_TEST_CASE("search: unreachable nodes are not yielded", "[graph]", DefaultHeuristic, ExplicitZero)
{
    // 0 -> 1 -> 2, 3 -> 0 (3 unreachable from 0)
    const std::vector<std::vector<int>> adj{{1}, {2}, {}, {0}};
    auto got = collect(searchWith<TestType>(0, [&](int n) { return adj[n]; }));
    checkAgainst(got, {0, 1, 2, Inf});
}

TEMPLATE_TEST_CASE("search: unit weights on random grids match reference distances", "[graph]", DefaultHeuristic,
                   ExplicitZero)
{
    std::mt19937 rng{12345};
    for (int trial = 0; trial < 50; ++trial)
    {
        auto g = randomGrid(rng, 12, 9, 0.3);
        auto got = collect(searchWith<TestType>(0, g.neighbours()));
        checkAgainst(got, gridReference(g, 0));
    }
}

TEMPLATE_TEST_CASE("search: unit weights on random directed graphs match reference distances", "[graph]",
                   DefaultHeuristic, ExplicitZero)
{
    // Grids are symmetric and planar; this adds one-way edges, long jumps and nodes reachable only
    // via detours. Weights from the generator are ignored: neighbours yields bare nodes.
    std::mt19937 rng{2468};
    for (int trial = 0; trial < 50; ++trial)
    {
        constexpr int N = 60;
        const auto adj = randomWeighted(rng, N, 2, 1);
        auto nb = [&](int n) { return adj[n] | vw::keys | rg::to<std::vector>(); };
        auto got = collect(searchWith<TestType>(0, nb));
        checkAgainst(got, bellmanFord(N, 0, [&](int u) { return adj[u]; }));
    }
}

TEST_CASE("search: default and explicit zero heuristic give the same distances", "[graph]")
{
    // Large, mostly open grids from random starts: wide tiers with many equally distant nodes.
    // Yield order within a distance is unspecified, so compare per-node distances, not sequences.
    std::mt19937 rng{1357};
    for (int trial = 0; trial < 20; ++trial)
    {
        auto g = randomGrid(rng, 40, 30, 0.1);
        std::uniform_int_distribution<int> cell{0, g.w * g.h - 1};
        int start = cell(rng);
        g.cells[start] = '.';

        auto distances = [&](auto&& s)
        {
            std::vector<long> out(g.w * g.h, Inf);
            long prev = 0;
            for (auto [d, n] : s)
            {
                CHECK(out[n] == Inf); // once each
                CHECK(d >= prev);     // zero is consistent, so distances never decrease
                out[n] = d;
                prev = d;
            }
            return out;
        };
        const auto viaDefault = distances(searchWith<DefaultHeuristic>(start, g.neighbours()));
        const auto viaExplicit = distances(searchWith<ExplicitZero>(start, g.neighbours()));
        CHECK(viaDefault == viaExplicit);
        CHECK(viaDefault == gridReference(g, start));
    }
}

TEST_CASE("search: weighted graph where the fewest-hop path is not the shortest", "[graph]")
{
    // 0 -10-> 3 directly, but 0 -1-> 1 -1-> 2 -1-> 3 is cheaper; also exercises stale heap entries
    const WGraph adj{{{3, 10}, {1, 1}}, {{2, 1}}, {{3, 1}}, {}};
    auto got = collect(search(0, [&](int n) { return adj[n]; }));
    REQUIRE(got == std::vector<std::pair<long, int>>{{0, 0}, {1, 1}, {2, 2}, {3, 3}});
}

TEST_CASE("search: weighted random graphs match Bellman-Ford", "[graph]")
{
    std::mt19937 rng{999};
    for (int trial = 0; trial < 50; ++trial)
    {
        constexpr int N = 40;
        auto adj = randomWeighted(rng, N, 3, 20);
        auto got = collect(search(0, [&](int n) { return adj[n]; }));
        checkAgainst(got, bellmanFord(N, 0, [&](int u) { return adj[u]; }));
    }
}

// Small-distance frontiers may use a dense structure with a fallback for large distances (currently buckets below
// 1000, a heap above). These use distances on both sides of that, so entries are split between the two.
TEST_CASE("search: weighted random graphs with a wide distance range match Bellman-Ford", "[graph]")
{
    std::mt19937 rng{4242};
    bool sawSmall = false;
    bool sawLarge = false;
    for (int trial = 0; trial < 50; ++trial)
    {
        constexpr int N = 60;
        auto adj = randomWeighted(rng, N, 3, 400);
        auto ref = bellmanFord(N, 0, [&](int u) { return adj[u]; });
        for (auto d : ref)
        {
            sawSmall |= d != Inf && d > 0 && d < 1000;
            sawLarge |= d != Inf && d >= 1000;
        }
        auto got = collect(search(0, [&](int n) { return adj[n]; }));
        checkAgainst(got, ref);
    }
    // guard that the test still covers what it is meant to
    CHECK(sawSmall);
    CHECK(sawLarge);
}

TEST_CASE("search: a node first reached at a large distance and then improved to a small one", "[graph]")
{
    // Node 2: reached at 5000 (0 -> 2), then improved to 15 (0 -> 1 -> 2): a stale large entry behind a small one.
    // Node 3: reached at 3005 (via 1), then improved to 2015 (via 2): a stale large entry behind a large one.
    // Node 4 continues from a large distance.
    const WGraph adj{{{2, 5000}, {1, 5}}, {{2, 10}, {3, 3000}}, {{3, 2000}}, {{4, 1}}, {}};
    auto got = collect(search(0, [&](int n) { return adj[n]; }));
    REQUIRE(got == std::vector<std::pair<long, int>>{{0, 0}, {5, 1}, {15, 2}, {2015, 3}, {2016, 4}});
}

TEST_CASE("search: A* with large distances", "[graph]")
{
    // Line graph with heavy edges; the heuristic is the exact remaining distance, so f is large from the start.
    static constexpr int N = 30;
    static constexpr long W = 250;
    auto nb = [](int n)
    {
        std::vector<WEdge> out;
        if (n + 1 < N)
        {
            out.emplace_back(n + 1, W);
        }
        if (n + 2 < N)
        {
            out.emplace_back(n + 2, 3 * W); // never better than two single steps
        }
        return out;
    };
    auto h = [](int n) { return (N - 1 - n) * W; };
    auto got = collect(search(0, nb, h));
    REQUIRE(got.size() == N);
    for (auto [d, n] : got)
    {
        CHECK(d == n * W);
    }
}

TEST_CASE("search: neighbours may return a lazy view of prvalue edges", "[graph]")
{
    auto nb = [](int n)
    { return vw::iota(1, 3) | vw::transform([n](int k) { return WEdge{n + k, static_cast<long>(k * k)}; }); };
    // edges n -> n+1 (cost 1), n -> n+2 (cost 4); cheapest is always single steps
    auto s = search(0, nb);
    auto got = collect(s | vw::take(6));
    REQUIRE(got == std::vector<std::pair<long, int>>{{0, 0}, {1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}});
}

// ---- A* --------------------------------------------------------------------------------------

TEST_CASE("search: A* with a consistent heuristic gives true distances", "[graph]")
{
    std::mt19937 rng{4242};
    for (int trial = 0; trial < 50; ++trial)
    {
        auto g = randomGrid(rng, 15, 10, 0.25);
        const int target = g.w * g.h - 1;
        g.cells[target] = '.';
        const int tx = target % g.w, ty = target / g.w;
        auto manhattan = [&](int i) { return static_cast<long>(std::abs(i % g.w - tx) + std::abs(i / g.w - ty)); };

        auto ref = gridReference(g, 0);
        // Every yielded node must have its true distance and appear once; A* yields in f order, not g
        // order, so distances aren't checked for monotonicity.
        std::vector<int> seen(ref.size(), 0);
        long found = Inf;
        for (auto [d, n] : search(0, g.neighbours(), manhattan))
        {
            CHECK(d == ref[n]);
            ++seen[n];
            if (n == target)
            {
                found = d;
                break;
            }
        }
        CHECK(found == ref[target]);
        CHECK(rg::all_of(seen, [](int c) { return c <= 1; }));
    }
}

TEST_CASE("search: A* with an admissible but inconsistent heuristic", "[graph]")
{
    // h is either the exact remaining distance or 0, chosen per cell at random. It never overestimates
    // (admissible), but drops by far more than one step between neighbours (inconsistent), so children
    // get pushed with a smaller f than their parent and land at the heap front while the parent is
    // being expanded. Nodes can be reopened, i.e. yielded more than once.
    std::mt19937 rng{777};
    std::bernoulli_distribution exact{0.5};
    int totalReopens = 0;
    for (int trial = 0; trial < 50; ++trial)
    {
        auto g = randomGrid(rng, 15, 10, 0.2);
        const int target = g.w * g.h - 1;
        g.cells[target] = '.';
        const auto ref = gridReference(g, 0);
        const auto toTarget = gridReference(g, target); // undirected, so distance-to-target
        std::vector<long> hv(ref.size());
        for (std::size_t i = 0; i < hv.size(); ++i)
        {
            hv[i] = (toTarget[i] != Inf && exact(rng)) ? toTarget[i] : 0;
        }

        std::vector<long> lastYield(ref.size(), Inf);
        long firstTarget = Inf;
        for (auto [d, n] : search(0, g.neighbours(), [&](int i) { return hv[i]; }))
        {
            // Every yield is a real path length, and a reopened node only comes back with a shorter one.
            CHECK(d >= ref[n]);
            CHECK(d < lastYield[n]);
            if (lastYield[n] != Inf)
            {
                ++totalReopens;
            }
            lastYield[n] = d;
            if (n == target && firstTarget == Inf)
            {
                firstTarget = d;
            }
        }
        // Admissibility is enough for the first time the target comes out to be optimal...
        CHECK(firstTarget == ref[target]);
        // ...and once drained, every reachable node has been yielded with its true distance.
        CHECK(lastYield == ref);
    }
    // Guard that the fixture actually exercises reopening; otherwise this is just another A* test.
    CHECK(totalReopens > 0);
}

TEST_CASE("search: A* expands fewer nodes than Dijkstra on an open grid", "[graph]")
{
    Grid g{30, 30, std::string(900, '.')};
    const int target = 899;
    auto manhattan = [&](int i) { return static_cast<long>((29 - i % 30) + (29 - i / 30)); };
    auto countUntilTarget = [&](auto&& s)
    {
        int count = 0;
        for (auto [d, n] : s)
        {
            ++count;
            if (n == target)
            {
                CHECK(d == 58);
                break;
            }
        }
        return count;
    };
    auto astar = countUntilTarget(search(0, g.neighbours(), manhattan));
    auto dijkstra = countUntilTarget(search(0, g.neighbours()));
    CHECK(astar < dijkstra);
}

// ---- Laziness / resumption -------------------------------------------------------------------

TEMPLATE_TEST_CASE("search: piping an lvalue resumes the same search", "[graph]", DefaultHeuristic, ExplicitZero)
{
    auto nb = [](int n) { return std::vector<int>{n + 1}; };
    auto s = searchWith<TestType>(0, nb);
    auto first = collect(s | vw::take(2));
    auto second = collect(s | vw::take(2));
    // second take continues; exact boundary depends on take's increment, so compare against one long run
    auto whole = collect(searchWith<TestType>(0, nb) | vw::take(5));
    REQUIRE(first == std::vector<std::pair<long, int>>{whole[0], whole[1]});
    REQUIRE(second.size() == 2);
    CHECK(second[0].second > first[1].second);
    CHECK(rg::is_sorted(second));
}

TEMPLATE_TEST_CASE("search: neighbours is called lazily", "[graph]", DefaultHeuristic, ExplicitZero)
{
    int calls = 0;
    auto s = searchWith<TestType>(0,
                                  [&calls](int n)
                                  {
                                      ++calls;
                                      return std::vector<int>{n + 1};
                                  });
    auto it = s.begin();
    CHECK(calls == 0);
    CHECK((*it).second == 0);
    ++it;
    CHECK(calls == 1);
    CHECK((*it).second == 1);
}

// ---- Callable / ownership edge cases ---------------------------------------------------------

TEMPLATE_TEST_CASE("search: mutable and move-only neighbour callables", "[graph]", DefaultHeuristic, ExplicitZero)
{
    auto mutableNb = [count = 0](int n) mutable
    {
        ++count;
        return std::vector<int>{n + count};
    };
    auto got = collect(searchWith<TestType>(0, mutableNb) | vw::take(3));
    REQUIRE(got.size() == 3);

    auto moveOnly = [p = std::make_unique<int>(2)](int n) { return std::vector<int>{n + *p}; };
    auto got2 = collect(searchWith<TestType>(0, std::move(moveOnly)) | vw::take(3));
    REQUIRE(got2 == std::vector<std::pair<long, int>>{{0, 0}, {1, 2}, {2, 4}});
}

TEMPLATE_TEST_CASE("search: range can be moved and move-assigned before iteration", "[graph]", DefaultHeuristic,
                   ExplicitZero)
{
    auto nb = [w = 3](int n) { return std::vector<int>{n + w}; };
    auto a = searchWith<TestType>(0, nb);
    auto b = std::move(a);
    REQUIRE(collect(b | vw::take(3)) == std::vector<std::pair<long, int>>{{0, 0}, {1, 3}, {2, 6}});

    auto c = searchWith<TestType>(0, nb);
    auto d = searchWith<TestType>(100, nb);
    c = std::move(d);
    REQUIRE(collect(c | vw::take(2)) == std::vector<std::pair<long, int>>{{0, 100}, {1, 103}});
}

// ---- Customisation ---------------------------------------------------------------------------

TEMPLATE_TEST_CASE("search: non-integral nodes and custom Map / Dist", "[graph]", DefaultHeuristic, ExplicitZero)
{
    using P = std::pair<int, int>;
    auto nb = [](P p)
    {
        std::vector<P> out;
        if (p.first < 3)
        {
            out.emplace_back(p.first + 1, p.second);
        }
        if (p.second < 3)
        {
            out.emplace_back(p.first, p.second + 1);
        }
        return out;
    };

    auto s = searchWith<TestType, P, int, std::map<P, int>>(P{0, 0}, nb);
    STATIC_CHECK(
        std::same_as<std::remove_cvref_t<decltype(std::get<0>(std::declval<rg::range_reference_t<decltype(s)>>()))>,
                     int>);
    int count = 0;
    for (auto [d, p] : s)
    {
        CHECK(d == p.first + p.second);
        ++count;
    }
    CHECK(count == 16);
}

TEMPLATE_TEST_CASE("search: string nodes", "[graph]", DefaultHeuristic, ExplicitZero)
{
    // Word-ladder-ish: append 'a' or 'b' up to length 3
    auto nb = [](const std::string& s)
    {
        std::vector<std::string> out;
        if (s.size() < 3)
        {
            out.push_back(s + "a");
            out.push_back(s + "b");
        }
        return out;
    };
    int count = 0;
    for (auto [d, s] : searchWith<TestType>(std::string{}, nb))
    {
        CHECK(d == static_cast<long>(s.size()));
        ++count;
    }
    CHECK(count == 1 + 2 + 4 + 8);
}
// NOLINTEND
