#pragma once

#include <cassert>
#include <climits>
#include <concepts>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <ranges>
#include <utility>
#include <vector>

namespace aoc
{
using std::size_t;

template <typename Node, std::integral Dist, size_t sizeHint = {}> struct OpenAddressHashMap
{
    using Metadata = uint8_t;
    using Group = uint64_t;

    static constexpr auto GroupWidth = sizeof(Group) / sizeof(Metadata);

    static constexpr uint8_t Present = 0x80U;
    static constexpr uint8_t Empty = 0x00U;
    static constexpr uint8_t Tombstone = 0x7FU;

    static constexpr auto LoadFactorNumerator = 1;
    static constexpr auto LoadFactorDenominator = 2;
    static constexpr auto FastGrowLimit = 1UZ << 12UZ;
    static constexpr auto FastGrowFactor = 16UZ;

    std::vector<std::pair<Node, Dist>> data;
    std::vector<uint8_t> metadata;
    size_t capacity{};
    size_t used{};
    size_t mask{};

    static constexpr auto Broadcast1 = 0x0101010101010101UZ;
    static constexpr auto BroadcastHighBit = Broadcast1 * 0x80UZ;
    struct GroupIterator
    {
        using iterator_concept = std::input_iterator_tag;
        using difference_type = std::ptrdiff_t;
        using value_type = std::size_t;
        std::vector<uint8_t> const* metadata{};
        size_t index{};
        size_t step = GroupWidth;
        // Broadcast (~Target), so group ^ mask has 0xFF for bytes that were == target
        Group mask{};
        Group group{};
        Group targetPositions{};

        GroupIterator(std::vector<Metadata>* metadata, size_t index, Metadata target)
            : metadata{metadata}, index{index}, mask{~(Broadcast1 * target)}
        {
            setup();
        }
        GroupIterator(std::vector<Metadata>& metadata, size_t index, Metadata target)
            : metadata{&metadata}, index{index}, mask{~(Broadcast1 * target)}
        {
            setup();
        }

        auto setup()
        {

            readGroup();
            while (!targetPositions && !emptyPositions())
            {
                nextGroup();
            }
        }

        [[nodiscard]] auto operator*() const
        {
            auto slot = index + (std::countr_zero(targetPositions) / CHAR_BIT);
            if (slot >= metadata->size())
            {
                slot -= metadata->size();
            }
            return slot;
        }

        static constexpr auto zeroPositionsFor(Group packed)
        {
            auto highBits = packed & BroadcastHighBit;
            packed &= ~BroadcastHighBit;
            packed += Broadcast1;
            packed &= highBits;
            return packed;
        }

        [[nodiscard]] auto emptyPositions() const
        {
            return (group - Broadcast1) & ~group & BroadcastHighBit;
        }

        [[nodiscard]] auto emptySlot() const
        {
            auto slot = index + std::countr_zero(emptyPositions()) / CHAR_BIT;
            if (slot >= metadata->size())
            {
                slot -= metadata->size();
            }
            return slot;
        }

        auto readGroup() -> void
        {
            auto bytes = std::array<uint8_t, GroupWidth>{};
            // NOLINTNEXTLINE(readability-qualified-auto)
            auto out =
                std::ranges::copy(std::span(*metadata).subspan(index) | std::views::take(GroupWidth), bytes.begin())
                    .out;
            auto rem = std::distance(out, bytes.end());
            std::ranges::copy_n(metadata->begin(), rem, out);
            group = std::bit_cast<Group>(bytes);
            targetPositions = zeroPositionsFor(group ^ mask);
        }

        auto nextGroup()
        {
            if (index < step)
            {
                index += metadata->size();
            }
            index -= step;
            step += GroupWidth;
            if (step >= metadata->size())
            {
                step -= metadata->size();
            }
            readGroup();
        }

        auto& operator++()
        {
            targetPositions &= (targetPositions - 1);
            while (!targetPositions && !emptyPositions())
            {
                nextGroup();
            }
            return *this;
        }

        auto operator++(int) -> void
        {
            ++(*this);
        }

        friend bool operator==(const GroupIterator& lhs, std::default_sentinel_t /*unused*/)
        {
            return !lhs.targetPositions;
        }
    };

    OpenAddressHashMap(std::initializer_list<std::pair<Node, Dist>> seed)
    {
        if constexpr (sizeHint > 0)
        {
            constexpr auto cap = []()
            {
                auto c = GroupWidth;
                while (c * LoadFactorNumerator < sizeHint * LoadFactorDenominator)
                {
                    c *= 2;
                }
                return c;
            }();
            rehash(cap);
        }
        for (auto& p : seed)
        {
            insert(std::move(p));
        }
    }

    auto grow() -> void
    {
        if (capacity == 0)
        {
            rehash(GroupWidth);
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
        auto pMetadata = std::vector<uint8_t>(size, Empty);
        std::swap(pData, data);
        std::swap(pMetadata, metadata);
        capacity = size;
        mask = capacity - 1;
        used = 0;
        assert(pMetadata.size() % GroupWidth == 0);
        for (size_t i = 0; i + GroupWidth <= pMetadata.size(); i += GroupWidth)
        {
            uint64_t group{};
            std::memcpy(&group, &pMetadata[i], GroupWidth);
            constexpr auto PresentMask = 0x8080808080808080UZ;
            group &= PresentMask;
            while (group)
            {
                auto offset = std::countr_zero(group) / CHAR_BIT;
                uncheckedInsert(pData[i + offset]);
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

    auto hash(const Node& n)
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
        auto it = GroupIterator(metadata, slot, Empty);

        ++used;
        metadata[*it] = h2;
        data[*it] = std::move(p);
    }

    constexpr auto zeroBitfield(uint64_t group)
    {
        // looking for 0 bytes - negate, now we're looking for 0xFF
        group = ~group;
        auto highBits = group & BroadcastHighBit;
        group &= ~BroadcastHighBit;
        // zeroing out the most significant bit, all bytes are now 0x7F and lower.  if we add 1 to 0x7F, it carries
        // into the high bit.  If we add 1 to any smaller number, no carry
        group += Broadcast1;
        // now we have a 1 in the high bit everywhere we had 7F, and we just need to also check that the original
        // high bit was 1, and mask, which highBits already is
        group &= highBits;
        return group;
    }

    auto findSlot(const Node& n)
    {
        auto [slot, h2] = hash(n);
        auto it = GroupIterator(metadata, slot, h2);
        while (it != std::default_sentinel)
        {
            if (data[*it].first == n)
            {
                return std::make_tuple(*it, h2);
            }
            ++it;
        }
        return std::make_tuple(it.emptySlot(), h2);
    }

    auto isPresent(size_t slot) -> bool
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
        auto [slot, h2] = self.findSlot(n);
        if (!self.isPresent(slot))
        {
            throw std::out_of_range{"No such element"};
        }
        return self.data[slot].second;
    }

    // NOLINTNEXTLINE
    auto try_emplace(Node n, Dist d)
    {
        ensureSpaceToAdd();
        auto [slot, h2] = findSlot(n);
        if (!(isPresent(slot)))
        {
            data[slot] = {std::move(n), d};
            metadata[slot] = h2;
            ++used;
            return std::make_tuple(&data[slot], true);
        }
        return std::make_tuple(&data[slot], false);
    }
};
} // namespace aoc
