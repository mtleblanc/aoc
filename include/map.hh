#pragma once

#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <climits>
#include <concepts>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace aoc
{
using std::size_t;

namespace _detail
{
using Metadata = uint8_t;
using Group = uint64_t;
using Bitmask = uint64_t;

static constexpr auto GroupWidth = sizeof(Group) / sizeof(Metadata);

static constexpr Metadata Present = 0x80U;
static constexpr Metadata Empty = 0x00U;
static constexpr Metadata Tombstone = 0x7FU;

static constexpr auto Broadcast1 = 0x0101010101010101UZ;
static constexpr auto BroadcastHighBit = Broadcast1 * 0x80UZ;

template <typename T> struct Capacity
{
    T capacity;

    // Intended for cases where at most one adjustment is needed, so faster than %
    [[nodiscard]] T wrap(T val) const
    {
        while (val >= capacity)
        {
            val -= capacity;
        }
        if constexpr (std::is_signed_v<T>)
        {
            while (val < 0)
            {
                val += capacity;
            }
        }
        return val;
    }

    [[nodiscard]] T wrapSub(T lhs, T rhs) const
    {
        if constexpr (std::is_signed_v<T>)
        {
            return wrap(lhs - rhs);
        }
        while (rhs > lhs)
        {
            lhs += capacity;
        }
        return wrap(lhs - rhs);
    }
};

struct GroupIterator
{
    using iterator_concept = std::input_iterator_tag;
    using difference_type = std::ptrdiff_t;
    using value_type = std::size_t;

    const std::vector<Metadata>* metadata{};
    Capacity<size_t> capacity;
    size_t index{};
    size_t step = GroupWidth;
    Group group{};
    Bitmask empty{};
    // Broadcast (~Target), so group ^ mask has 0xFF for bytes that were == target

    GroupIterator(const std::vector<Metadata>* metadata, size_t index)
        : metadata{metadata}, capacity{metadata->size()}, index{index}
    {
        readGroup();
    }

    auto readEmpty() -> void
    {
        empty = (group - Broadcast1) & ~group & BroadcastHighBit;
    }

    [[nodiscard]] auto emptySlot() const
    {
        return capacity.wrap(index + std::countr_zero(empty) / CHAR_BIT);
    }

    [[nodiscard]] auto slot(size_t offset) const
    {

        return capacity.wrap(index + offset);
    }

    [[nodiscard]] auto operator*() const
    {
        return group;
    }

    auto readGroup() -> void
    {
        auto bytes = std::array<Metadata, GroupWidth>{};
        auto rem = metadata->size() - index;
        if (rem >= GroupWidth) [[likely]]
        {
            std::memcpy(&group, &(*metadata)[index], sizeof(group));
            return;
        }
        // NOLINTNEXTLINE(readability-qualified-auto)
        auto out = std::ranges::copy(std::span(*metadata).subspan(index), bytes.begin()).out;
        std::ranges::copy_n(metadata->begin(), static_cast<long>(GroupWidth - rem), out);
        group = std::bit_cast<Group>(bytes);
    }

    auto& operator++()
    {
        readEmpty();
        if (empty)
        {
            return *this;
        }
        index = capacity.wrapSub(index, step);
        step = capacity.wrap(step + GroupWidth);
        readGroup();
        return *this;
    }

    auto operator++(int) -> void
    {
        ++(*this);
    }

    friend bool operator==(const GroupIterator& lhs, std::default_sentinel_t /*unused*/)
    {
        return lhs.empty;
    }
};

constexpr auto zeroPositionsFor(Group packed)
{
    auto highBits = packed & BroadcastHighBit;
    packed &= ~BroadcastHighBit;
    packed += Broadcast1;
    packed &= highBits;
    return packed;
}

struct BitmaskIterator
{
    using iterator_concept = std::input_iterator_tag;
    using difference_type = std::ptrdiff_t;
    using value_type = std::size_t;

    GroupIterator gIt;
    Bitmask targetPositions{};
    Group mask{};

    BitmaskIterator(const std::vector<Metadata>* metadata, size_t index, Metadata target)
        : gIt{metadata, index}, mask{~(Broadcast1 * target)}
    {
        init();
    }
    BitmaskIterator(const std::vector<Metadata>& metadata, size_t index, Metadata target)
        : gIt{&metadata, index}, mask{~(Broadcast1 * target)}
    {
        init();
    }

    auto advanceUntilValid() -> void
    {
        while (!targetPositions && ++gIt != std::default_sentinel)
        {
            targetPositions = zeroPositionsFor(*gIt ^ mask);
        }
    }

    auto init() -> void
    {
        targetPositions = zeroPositionsFor(*gIt ^ mask);
        advanceUntilValid();
    }

    [[nodiscard]] auto operator*() const
    {
        return gIt.slot(std::countr_zero(targetPositions) / CHAR_BIT);
    }

    auto& operator++()
    {
        targetPositions &= (targetPositions - 1);
        advanceUntilValid();
        return *this;
    }

    auto operator++(int) -> void
    {
        ++(*this);
    }

    friend bool operator==(const BitmaskIterator& lhs, std::default_sentinel_t /*unused*/)
    {
        return !lhs.targetPositions;
    }
};
} // namespace _detail

template <typename Node, std::integral Dist, size_t sizeHint = {}> struct OpenAddressHashMap
{

    static constexpr auto LoadFactorNumerator = 1;
    static constexpr auto LoadFactorDenominator = 2;
    static constexpr auto FastGrowLimit = 1UZ << 12UZ;
    static constexpr auto FastGrowFactor = 16UZ;

    static constexpr auto GroupWidth = _detail::GroupWidth;
    static constexpr auto Empty = _detail::Empty;
    static constexpr auto Present = _detail::Present;

    static constexpr auto InitialWidth = []()
    {
        auto c = GroupWidth;
        while (c * LoadFactorNumerator < sizeHint * LoadFactorDenominator)
        {
            c *= 2;
        }
        return c;
    }();

    using Metadata = _detail::Metadata;
    using Group = _detail::Group;

    std::vector<std::pair<Node, Dist>> data;
    std::vector<Metadata> metadata;
    size_t capacity{};
    size_t used{};
    size_t mask{};

    OpenAddressHashMap(std::initializer_list<std::pair<Node, Dist>> seed)
    {
        rehash(InitialWidth);
        for (auto& p : seed)
        {
            insert(std::move(p));
        }
    }

    OpenAddressHashMap() = default;

    auto grow() -> void
    {
        if (capacity == 0)
        {
            rehash(InitialWidth);
            return;
        }
        if (capacity <= FastGrowLimit)
        {
            rehash(capacity * FastGrowFactor);
            return;
        }
        rehash(capacity * 2);
    }

    auto rehash(std::size_t size) -> void
    {
        auto pData = std::vector<std::pair<Node, Dist>>(size);
        auto pMetadata = std::vector<Metadata>(size, Empty);
        std::swap(pData, data);
        std::swap(pMetadata, metadata);
        capacity = size;
        mask = capacity - 1;
        used = 0;
        assert(pMetadata.size() % GroupWidth == 0);
        for (size_t i = 0; i + GroupWidth <= pMetadata.size(); i += GroupWidth)
        {
            Group group{};
            std::memcpy(&group, &pMetadata[i], GroupWidth);
            constexpr auto PresentMask = 0x8080808080808080UZ;
            group &= PresentMask;
            while (group)
            {
                auto offset = std::countr_zero(group) / CHAR_BIT;
                uncheckedInsert(std::move(pData[i + offset]));
                group &= group - 1;
            }
        }
    }

    auto ensureSpaceToAdd() -> void
    {
        // +1 on RHS covers capacity == 0 case
        if (capacity * LoadFactorNumerator < used * LoadFactorDenominator + 1)
        {
            grow();
        }
    }

    [[nodiscard]] auto hash(const Node& n) const
    {
        auto h = std::hash<Node>{}(n);
        // NOLINTBEGIN
        h ^= h >> 33;
        h *= 0xff51afd7ed558ccd;
        h ^= h >> 33;
        h *= 0xc4ceb9fe1a85ec53;
        h ^= h >> 33;
        return std::make_tuple((h >> 7) & mask, Present | (h & 0x7F));
        // NOLINTEND
    }

    // assumes we have capacity and that n is not already present
    auto uncheckedInsert(std::pair<Node, Dist> p) -> void
    {
        auto [slot, h2] = hash(p.first);
        auto it = _detail::GroupIterator(&metadata, slot);
        while (it != std::default_sentinel)
        {
            ++it;
        }
        auto emptySlot = it.emptySlot();

        ++used;
        metadata[emptySlot] = h2;
        data[emptySlot] = std::move(p);
    }

    [[nodiscard]] auto findSlot(const Node& n) const
    {
        auto [slot, h2] = hash(n);
        auto it = _detail::BitmaskIterator(metadata, slot, h2);
        while (it != std::default_sentinel)
        {
            if (data[*it].first == n)
            {
                return std::make_tuple(*it, h2);
            }
            ++it;
        }
        return std::make_tuple(it.gIt.emptySlot(), h2);
    }

    [[nodiscard]] auto isPresent(size_t slot) const -> bool
    {
        return metadata[slot] & Present;
    }

    auto insert(std::pair<Node, Dist> p)
    {
        ensureSpaceToAdd();
        auto [slot, h2] = findSlot(p.first);
        if (!isPresent(slot))
        {
            ++used;
        }
        data[slot] = std::move(p);
        metadata[slot] = h2;
    }

    auto& at(this auto&& self, const Node& n)
    {
        if (self.used == 0)
        {
            throw std::out_of_range{"No such element"};
        }
        auto [slot, h2] = self.findSlot(n);
        if (!self.isPresent(slot))
        {
            throw std::out_of_range{"No such element"};
        }
        return self.data[slot].second;
    }

    // NOLINTNEXTLINE
    auto try_emplace(const Node& n, Dist d)
    {
        ensureSpaceToAdd();
        auto [slot, h2] = findSlot(n);
        if (!(isPresent(slot)))
        {
            data[slot] = {n, d};
            metadata[slot] = h2;
            ++used;
            return std::make_tuple(&data[slot], true);
        }
        return std::make_tuple(&data[slot], false);
    }
};

struct BytesHashable
{
    constexpr auto operator<=>(const BytesHashable&) const = default;
};
} // namespace aoc

template <typename T>
    requires std::derived_from<T, aoc::BytesHashable>
struct std::hash<T>
{
    constexpr std::size_t operator()(const T& s) const
    {
        static_assert(std::has_unique_object_representations_v<T>);
        auto bytes = std::array<std::byte, sizeof(T)>{};
        std::memcpy(bytes.data(), &s, sizeof(T));
        uint64_t hash{};
        for (auto i = 0UZ; i < sizeof(T); i += sizeof(uint64_t))
        {
            uint64_t word{};
            std::memcpy(&word, bytes.data() + i, std::min(sizeof(word), sizeof(T) - i));
            // NOLINTNEXTLINE(*-magic-numbers)
            hash = (hash ^ word) * 0x9E3779B97F4A7C15ULL;
        }
        return hash;
    }
};
