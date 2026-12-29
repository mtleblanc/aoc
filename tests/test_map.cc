// NOLINTBEGIN
// map.hh first: checks the header is self-contained.
#include "map.hh"

#include "inplace_vector.hh"
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <random>
#include <set>
#include <stdexcept>
#include <unordered_map>
#include <vector>

using namespace aoc;
namespace d = aoc::_detail;

namespace
{
// Every key hashes identically: same home slot and same h2, so every lookup walks the full probe chain and
// every candidate needs the key comparison.
struct Colliding
{
    int v;
    friend bool operator==(Colliding, Colliding) = default;
};

// Only a few distinct hashes: long, interleaved chains with h2 collisions between different chains likely.
struct FewHashes
{
    int v;
    friend bool operator==(FewHashes, FewHashes) = default;
};
} // namespace

template <> struct std::hash<Colliding>
{
    size_t operator()(Colliding) const noexcept
    {
        return 12345;
    }
};

template <> struct std::hash<FewHashes>
{
    size_t operator()(FewHashes k) const noexcept
    {
        return static_cast<size_t>(k.v % 3);
    }
};

namespace
{
template <typename Map> size_t homeSlot(Map& m, const auto& key)
{
    return std::get<0>(m.hash(key));
}

// First n keys (searching upward from `from`) whose home slot is `slot`.
template <typename Map> std::vector<uint64_t> keysWithHome(Map& m, size_t slot, size_t n, uint64_t from = 0)
{
    std::vector<uint64_t> out;
    for (uint64_t k = from; out.size() < n; ++k)
    {
        if (homeSlot(m, k) == slot)
        {
            out.push_back(k);
        }
    }
    return out;
}

template <typename Map> bool contains(Map& m, const auto& key)
{
    auto [slot, h2] = m.findSlot(key);
    return m.isPresent(slot);
}

std::vector<d::Metadata> filled(size_t n, d::Metadata v)
{
    return std::vector<d::Metadata>(n, v);
}
} // namespace

// ---------------------------------------------------------------------------------------------------------------
// Capacity

TEST_CASE("map Capacity: wrap reduces values below twice the capacity", "[map]")
{
    auto c = d::Capacity<size_t>{16};
    for (size_t v = 0; v < 32; ++v)
    {
        INFO("v = " << v);
        REQUIRE(c.wrap(v) == v % 16);
    }
}

TEST_CASE("map Capacity: wrapSub is subtraction mod cap", "[map]")
{
    auto c = d::Capacity<size_t>{16};
    for (size_t a = 0; a < 16; ++a)
    {
        for (size_t b = 0; b <= 16; ++b)
        {
            INFO("a = " << a << ", b = " << b);
            REQUIRE(c.wrapSub(a, b) == (a + 32 - b) % 16);
        }
    }
}

TEST_CASE("map Capacity: signed wrap", "[map]")
{
    auto c = d::Capacity<long>{16};
    for (long v = -16; v < 32; ++v)
    {
        INFO("v = " << v);
        REQUIRE(c.wrap(v) == ((v % 16) + 16) % 16);
    }
}

// ---------------------------------------------------------------------------------------------------------------
// GroupIterator

TEST_CASE("map GroupIterator: reads the group starting at index", "[map]")
{
    auto md = std::vector<d::Metadata>(32);
    for (size_t i = 0; i < md.size(); ++i)
    {
        md[i] = static_cast<d::Metadata>(0x80 | i);
    }
    for (size_t index = 0; index < md.size(); ++index)
    {
        INFO("index = " << index);
        auto it = d::GroupIterator(&md, index);
        auto g = *it;
        for (size_t b = 0; b < d::GroupWidth; ++b)
        {
            // little-endian byte order: byte b of the group is slot index + b (wrapping)
            REQUIRE(static_cast<d::Metadata>(g >> (b * 8)) == md[(index + b) % md.size()]);
        }
    }
}

TEST_CASE("map GroupIterator: stops at the first group containing an empty", "[map]")
{
    auto md = filled(32, d::Present);
    md[20] = d::Empty;
    auto it = d::GroupIterator(&md, 20);
    ++it;
    REQUIRE(it == std::default_sentinel);
    REQUIRE(it.emptySlot() == 20);
}

TEST_CASE("map GroupIterator: emptySlot is the first empty in probe order including wrapped bytes", "[map]")
{
    for (size_t index = 0; index < 32; ++index)
    {
        for (size_t offset = 0; offset < d::GroupWidth; ++offset)
        {
            auto md = filled(32, d::Present);
            auto target = (index + offset) % 32;
            md[target] = d::Empty;
            // a later empty in the same group must not win
            if (offset + 1 < d::GroupWidth)
            {
                md[(target + 1) % 32] = d::Empty;
            }
            INFO("index = " << index << ", offset = " << offset);
            auto it = d::GroupIterator(&md, index);
            ++it;
            REQUIRE(it == std::default_sentinel);
            REQUIRE(it.emptySlot() == target);
        }
    }
}

TEST_CASE("map GroupIterator: tombstones and present bytes are not empty", "[map]")
{
    auto md = filled(16, d::Present | 0x7F);
    md[3] = d::Tombstone;
    md[5] = d::Present; // h2 == 0
    md[12] = d::Empty;
    auto it = d::GroupIterator(&md, 0);
    ++it;
    REQUIRE(it != std::default_sentinel); // group [0, 8) has no empty
    ++it;
    REQUIRE(it == std::default_sentinel);
    REQUIRE(it.emptySlot() == 12);
}

TEST_CASE("map GroupIterator: probe sequence visits every group start before repeating", "[map]")
{
    for (size_t cap : {8UZ, 16UZ, 64UZ, 256UZ})
    {
        for (size_t start : {0UZ, 3UZ, cap - 1})
        {
            INFO("cap = " << cap << ", start = " << start);
            auto md = filled(cap, d::Present);
            auto it = d::GroupIterator(&md, start);
            std::set<size_t> seen;
            for (size_t i = 0; i < cap / d::GroupWidth; ++i)
            {
                REQUIRE(it.index < cap);
                REQUIRE(seen.insert(it.index).second);
                REQUIRE((it.index + cap - start) % d::GroupWidth == 0);
                ++it;
                REQUIRE(it != std::default_sentinel);
            }
        }
    }
}

TEST_CASE("map GroupIterator: probe sequence is backward triangular", "[map]")
{
    auto md = filled(256, d::Present);
    auto it = d::GroupIterator(&md, 100);
    size_t expected = 100;
    for (size_t i = 1; i < 10; ++i)
    {
        ++it;
        expected = (expected + 256 - i * d::GroupWidth) % 256;
        INFO("i = " << i);
        REQUIRE(it.index == expected);
    }
}

// ---------------------------------------------------------------------------------------------------------------
// BitmaskIterator

namespace
{
std::vector<size_t> matches(std::vector<d::Metadata>& md, size_t index, d::Metadata target)
{
    std::vector<size_t> out;
    for (auto it = d::BitmaskIterator(md, index, target); it != std::default_sentinel; ++it)
    {
        out.push_back(*it);
    }
    return out;
}
} // namespace

TEST_CASE("map BitmaskIterator: yields matching slots in order and stops at an empty-containing group", "[map]")
{
    auto md = filled(32, d::Present | 1);
    md[2] = md[5] = d::Present | 9;
    md[6] = d::Empty;
    md[7] = d::Present | 9; // after the empty, but in the same group: still a candidate
    REQUIRE(matches(md, 0, d::Present | 9) == std::vector<size_t>{2, 5, 7});
}

TEST_CASE("map BitmaskIterator: no match and an empty in the first group is immediately at end", "[map]")
{
    auto md = filled(32, d::Present | 1);
    md[4] = d::Empty;
    auto it = d::BitmaskIterator(md, 0, d::Present | 9);
    REQUIRE(it == std::default_sentinel);
    REQUIRE(it.gIt.emptySlot() == 4);
}

TEST_CASE("map BitmaskIterator: a full group with no match continues to the next group", "[map]")
{
    // regression: a group with no matches and no empties must not look like the end
    auto md = filled(32, d::Present | 1);
    // the second group probed from 16 is [8, 16)
    md[10] = d::Present | 9;
    md[12] = d::Empty;
    auto it = d::BitmaskIterator(md, 16, d::Present | 9);
    REQUIRE(it != std::default_sentinel);
    REQUIRE(*it == 10);
    ++it;
    REQUIRE(it == std::default_sentinel);
    REQUIRE(it.gIt.emptySlot() == 12);
}

TEST_CASE("map BitmaskIterator: matches in wrapped bytes report in-range slots", "[map]")
{
    for (size_t index = 32 - d::GroupWidth + 1; index < 32; ++index)
    {
        for (size_t offset = 0; offset < d::GroupWidth; ++offset)
        {
            auto md = filled(32, d::Present | 1);
            md[(index + d::GroupWidth - 1) % 32] = d::Empty;
            auto target = (index + offset) % 32;
            md[target] = d::Present | 9;
            if (target == (index + d::GroupWidth - 1) % 32)
            {
                continue;
            }
            INFO("index = " << index << ", offset = " << offset);
            REQUIRE(matches(md, index, d::Present | 9) == std::vector<size_t>{target});
        }
    }
}

TEST_CASE("map BitmaskIterator: only exact byte matches with no neighbouring-value false positives", "[map]")
{
    // values adjacent to the target (and 0x80 / 0xFF edges) must not match
    for (int t = 0x80; t <= 0xFF; ++t)
    {
        auto md = std::vector<d::Metadata>{
            static_cast<d::Metadata>(t - 1),
            static_cast<d::Metadata>(t == 0xFF ? 0x80 : t + 1),
            static_cast<d::Metadata>(t ^ 0x01),
            static_cast<d::Metadata>(t),
            static_cast<d::Metadata>(t ^ 0x7F),
            d::Tombstone,
            static_cast<d::Metadata>(t),
            d::Empty,
        };
        INFO("target = " << t);
        REQUIRE(matches(md, 0, static_cast<d::Metadata>(t)) == std::vector<size_t>{3, 6});
    }
}

// ---------------------------------------------------------------------------------------------------------------
// OpenAddressHashMap

TEST_CASE("map: initializer list and at and insert overwrite", "[map]")
{
    auto m = OpenAddressHashMap<int, long>{{1, 10}, {2, 20}, {3, 30}};
    REQUIRE(m.used == 3);
    REQUIRE(m.at(1) == 10);
    REQUIRE(m.at(2) == 20);
    REQUIRE(m.at(3) == 30);

    m.insert({2, 200});
    REQUIRE(m.used == 3);
    REQUIRE(m.at(2) == 200);

    m.at(3) = 300;
    REQUIRE(m.at(3) == 300);
}

TEST_CASE("map: at throws for a missing key", "[map]")
{
    auto m = OpenAddressHashMap<int, long>{{1, 10}};
    REQUIRE_THROWS_AS(m.at(2), std::out_of_range);
}

TEST_CASE("map: at on a never-inserted map throws", "[map]")
{
    auto m = OpenAddressHashMap<int, long>{};
    REQUIRE(m.capacity == 0);
    REQUIRE_THROWS_AS(m.at(1), std::out_of_range);
}

TEST_CASE("map: try_emplace inserts once and reports existing entries", "[map]")
{
    auto m = OpenAddressHashMap<int, long>{};
    auto [p1, inserted1] = m.try_emplace(7, 70);
    REQUIRE(inserted1);
    REQUIRE(p1->first == 7);
    REQUIRE(p1->second == 70);

    auto [p2, inserted2] = m.try_emplace(7, 99);
    REQUIRE_FALSE(inserted2);
    REQUIRE(p2 == p1);
    REQUIRE(p2->second == 70);
    REQUIRE(m.used == 1);

    p2->second = 5;
    REQUIRE(m.at(7) == 5);
}

TEST_CASE("map: sizeHint pre-sizes so no rehash is needed up to the hint", "[map]")
{
    constexpr size_t Hint = 1000;
    auto m = OpenAddressHashMap<int, long, Hint>{};
    auto cap = m.capacity;
    REQUIRE(cap >= Hint * m.LoadFactorDenominator / m.LoadFactorNumerator);
    REQUIRE(std::has_single_bit(cap));
    for (int i = 0; i < static_cast<int>(Hint); ++i)
    {
        m.try_emplace(i, i);
    }
    REQUIRE(m.capacity == cap);
    for (int i = 0; i < static_cast<int>(Hint); ++i)
    {
        REQUIRE(m.at(i) == i);
    }
}

TEST_CASE("map: capacity stays a power of two and load stays within the load factor while growing", "[map]")
{
    auto m = OpenAddressHashMap<int, long>{};
    for (int i = 0; i < 100'000; ++i)
    {
        m.try_emplace(i, i);
        REQUIRE(std::has_single_bit(m.capacity));
        REQUIRE(m.capacity >= d::GroupWidth);
        REQUIRE(m.used * m.LoadFactorDenominator <= m.capacity * m.LoadFactorNumerator);
        REQUIRE(m.metadata.size() == m.capacity);
        REQUIRE(m.data.size() == m.capacity);
    }
}

TEST_CASE("map: rehash keeps every key reachable", "[map]")
{
    // regression: rehash must place keys with the same probe sequence lookups use. Re-placing at ~1/2 load
    // (same-size rehash) produces long probe chains, which real growth (to <= 1/4 load) rarely does.
    auto m = OpenAddressHashMap<uint64_t, long, 1UZ << 15>{};
    auto rng = std::mt19937_64{1};
    std::vector<uint64_t> keys;
    while ((m.used + 1) * m.LoadFactorDenominator <= m.capacity * m.LoadFactorNumerator)
    {
        keys.push_back(rng());
        m.try_emplace(keys.back(), static_cast<long>(keys.size()));
    }
    auto cap = m.capacity;
    m.rehash(cap);
    REQUIRE(m.used == keys.size());
    for (size_t i = 0; i < keys.size(); ++i)
    {
        INFO("i = " << i);
        REQUIRE(m.at(keys[i]) == static_cast<long>(i + 1));
    }
}

TEST_CASE("map: a probe that wraps past the end of the table", "[map]")
{
    // capacity 16 (one group spans most of it). Four keys sharing home slot 13 occupy 13, 14, 15 and then 0,
    // the first wrapped byte.
    auto m = OpenAddressHashMap<uint64_t, long, 8>{};
    REQUIRE(m.capacity == 16);
    auto keys = keysWithHome(m, 13, 5);
    for (size_t i = 0; i < keys.size(); ++i)
    {
        m.try_emplace(keys[i], static_cast<long>(i));
        REQUIRE(m.capacity == 16);
    }
    for (size_t i = 0; i < keys.size(); ++i)
    {
        INFO("i = " << i);
        REQUIRE(m.at(keys[i]) == static_cast<long>(i));
    }
    // slots 13, 14, 15, 0, 1 in probe order
    for (size_t s : {13UZ, 14UZ, 15UZ, 0UZ, 1UZ})
    {
        INFO("slot = " << s);
        REQUIRE(m.isPresent(s));
    }
}

TEST_CASE("map: a home slot whose whole group is full spills into the previous group", "[map]")
{
    auto m = OpenAddressHashMap<uint64_t, long, 32>{};
    REQUIRE(m.capacity == 64);
    auto keys = keysWithHome(m, 40, d::GroupWidth + 3);
    for (size_t i = 0; i < keys.size(); ++i)
    {
        m.try_emplace(keys[i], static_cast<long>(i));
    }
    for (size_t s = 40; s < 48; ++s)
    {
        REQUIRE(m.isPresent(s));
    }
    for (size_t s = 32; s < 35; ++s) // backward: group [32, 40)
    {
        REQUIRE(m.isPresent(s));
    }
    REQUIRE_FALSE(m.isPresent(48));
    for (size_t i = 0; i < keys.size(); ++i)
    {
        REQUIRE(m.at(keys[i]) == static_cast<long>(i));
    }
    REQUIRE_THROWS_AS(m.at(keysWithHome(m, 40, 1, keys.back() + 1)[0]), std::out_of_range);
}

TEMPLATE_TEST_CASE("map: pathological hashes still give correct results", "[map]", Colliding, FewHashes)
{
    auto m = OpenAddressHashMap<TestType, long>{};
    constexpr int N = 600;
    for (int i = 0; i < N; ++i)
    {
        auto [p, inserted] = m.try_emplace(TestType{i}, i);
        REQUIRE(inserted);
        REQUIRE_FALSE(std::get<1>(m.try_emplace(TestType{i}, -1)));
    }
    REQUIRE(m.used == N);
    for (int i = 0; i < N; ++i)
    {
        REQUIRE(m.at(TestType{i}) == i);
    }
    REQUIRE_THROWS_AS(m.at(TestType{N}), std::out_of_range);
    REQUIRE_THROWS_AS(m.at(TestType{-1}), std::out_of_range);
}

TEST_CASE("map: random operations match std::unordered_map", "[map]")
{
    auto rng = std::mt19937_64{42};
    for (auto range : {64ULL, 5'000ULL, 1ULL << 40})
    {
        INFO("key range = " << range);
        auto m = OpenAddressHashMap<uint64_t, long>{};
        auto ref = std::unordered_map<uint64_t, long>{};
        auto key = std::uniform_int_distribution<uint64_t>{0, range - 1};
        for (int step = 0; step < 50'000; ++step)
        {
            auto k = key(rng);
            auto v = static_cast<long>(rng() >> 1);
            switch (rng() % 4)
            {
            case 0:
                m.insert({k, v});
                ref.insert_or_assign(k, v);
                break;
            case 1:
            {
                auto [p, inserted] = m.try_emplace(k, v);
                auto [rit, rinserted] = ref.try_emplace(k, v);
                REQUIRE(inserted == rinserted);
                REQUIRE(p->second == rit->second);
                break;
            }
            default:
                if (auto rit = ref.find(k); rit != ref.end())
                {
                    REQUIRE(m.at(k) == rit->second);
                }
                else
                {
                    REQUIRE_THROWS_AS(m.at(k), std::out_of_range);
                }
            }
            REQUIRE(m.used == ref.size());
        }
        for (auto& [k, v] : ref)
        {
            REQUIRE(m.at(k) == v);
        }
    }
}

TEST_CASE("map: InPlaceVector keys", "[map]")
{
    using Key = InPlaceVector<uint16_t, 12>;
    auto m = OpenAddressHashMap<Key, int>{};
    auto rng = std::mt19937{7};
    std::vector<Key> keys;
    for (int i = 0; i < 20'000; ++i)
    {
        Key k;
        auto len = rng() % 13;
        for (size_t j = 0; j < len; ++j)
        {
            k.push_back(static_cast<uint16_t>(rng() % 4));
        }
        auto [p, inserted] = m.try_emplace(k, i);
        if (inserted)
        {
            keys.push_back(k);
        }
    }
    REQUIRE(m.used == keys.size());
    for (auto& k : keys)
    {
        REQUIRE_NOTHROW(m.at(k));
    }
}
// NOLINTEND
