#pragma once

#include <algorithm>
#include <bit>
#include <cassert>
#include <climits>
#include <cstdint>
#include <cstring>
#include <flat_map>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace aoc
{
template <typename T> struct MoveableBox : std::optional<T>
{
    MoveableBox() = default;
    MoveableBox(T&& t) : std::optional<T>(std::move(t)) {}
    MoveableBox(const T& t) : std::optional<T>(t) {}
    MoveableBox(const MoveableBox<T>&) = delete;
    MoveableBox(MoveableBox<T>&&) = default;
    MoveableBox& operator=(const MoveableBox<T>&) = delete;
    MoveableBox& operator=(MoveableBox<T>&& o) noexcept(std::is_nothrow_move_constructible_v<T>)
    {
        if (this != &o)
        {
            if (o)
            {
                std::optional<T>::emplace(std::move(*o));
            }
            else
            {
                std::optional<T>::reset();
            }
        }
        return *this;
    }
    ~MoveableBox() = default;
};

template <typename Node, std::integral Dist> struct HeapFrontier
{
    constexpr static auto proj = [](const auto& pair) { return pair.first; };

    std::vector<std::pair<Dist, Node>> frontier;
    Dist cachedDistance{};

    explicit HeapFrontier(std::pair<Dist, Node> p) : frontier{std::move(p)} {}
    [[nodiscard]] auto head() const
    {
        return std::make_pair(cachedDistance, std::ref(frontier.front().second));
    }

    [[nodiscard]] auto popHead()
    {
        std::ranges::pop_heap(frontier, std::greater{}, proj);
        auto ret = std::make_pair(cachedDistance, std::move(frontier.back().second));
        frontier.pop_back();
        return ret;
    }

    auto push(Dist dist, const Node& node)
    {
        frontier.emplace_back(dist, node);
        std::ranges::push_heap(frontier, std::greater{}, proj);
    }

    auto advanceHead(const auto& g, const auto& h)
    {
        while (!frontier.empty())
        {
            const auto& [f, next] = frontier.front();
            cachedDistance = g(next);
            if (f == cachedDistance + h(next))
            {
                return;
            }
            std::ignore = popHead();
        }
    }

    [[nodiscard]] auto empty() const
    {
        return frontier.empty();
    }
};

template <typename Node, std::integral Dist> struct BfsTieredFrontier
{
    std::vector<Node> frontier;
    std::vector<Node> nextFrontier;
    Dist depth{};
    explicit BfsTieredFrontier(std::pair<Dist, Node> start) : frontier{std::move(start.second)}, depth{start.first} {}

    [[nodiscard]] auto head() const
    {
        return std::make_pair(depth, std::ref(frontier.back()));
    }

    [[nodiscard]] auto popHead()
    {
        auto ret = std::make_pair(depth, std::move(frontier.back()));
        frontier.pop_back();
        return ret;
    }

    auto push(Dist /*unused*/, const Node& node)
    {
        nextFrontier.push_back(node);
    }

    auto advanceHead(const auto& /*unused*/, const auto& /*unused*/)
    {
        if (!frontier.empty())
        {
            return;
        }
        std::swap(frontier, nextFrontier);
        ++depth;
    }

    [[nodiscard]] auto empty() const
    {
        return frontier.empty();
    }
};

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

template <typename Dist> struct ZeroHeuristic
{
    constexpr static auto operator()(const auto& /*unused*/)
    {
        return Dist{};
    }
};

// Not a view on purpose.  Copies aren't cheap
// TODO: what do I want the constraint on Dist to be? Allow floats? Allow user defined types? Dist is freely copied
// throughout, never passed by reference and never moved, so potential performance costs for user defined
template <typename Node, std::integral Dist, typename Map, typename NeighbourF, typename HeuristicF> struct SearchRange
{
    using Edge = std::remove_cvref_t<std::ranges::range_reference_t<std::invoke_result_t<NeighbourF&, const Node&>>>;
    static constexpr bool unitWeights = std::same_as<Edge, Node>;
    static constexpr bool usesBfs = unitWeights && std::same_as<HeuristicF, ZeroHeuristic<Dist>>;

    Map g;
    MoveableBox<NeighbourF> neighbours;
    MoveableBox<HeuristicF> h;

    std::conditional_t<usesBfs, BfsTieredFrontier<Node, Dist>, HeapFrontier<Node, Dist>> frontier;

    SearchRange() = default;
    SearchRange(Node start, NeighbourF neighbours, HeuristicF h)
        : g{{start, {}}}, neighbours{std::move(neighbours)}, h{std::move(h)},
          frontier{{std::invoke(*(this->h), start), std::move(start)}}
    {
    }

    struct Iterator
    {
        using iterator_concept = std::input_iterator_tag;
        using difference_type = std::ptrdiff_t;
        using value_type = std::pair<Dist, Node>;

      private:
        SearchRange* range;

        // All these helpers could be const since all mutation is behind the range pointer, but mutating functions are
        // intentionally left non-const for type checking

        [[nodiscard]] auto h(const Node& node) const
        {
            return std::invoke(*range->h, node);
        }

        [[nodiscard]] auto g(const Node& node) const
        {
            return range->g.at(node);
        }

        [[nodiscard]] auto neighbours(const Node& node) const -> decltype(auto)
        {
            return std::invoke(*range->neighbours, node);
        }

        [[nodiscard]] auto head() const -> decltype(auto)
        {
            return range->frontier.head();
        }

        [[nodiscard]] auto popHead()
        {
            return range->frontier.popHead();
        }

        auto push(Dist dist, const Node& node)
        {
            range->frontier.push(dist, node);
        }

        auto advanceHead()
        {
            range->frontier.advanceHead([&](const auto& node) { return g(node); },
                                        [&](const auto& node) { return h(node); });
        }

        [[nodiscard]] auto empty() const
        {
            return range->frontier.empty();
        }

        auto relax(const Node& node, Dist dist)
        {
            auto [it, inserted] = range->g.try_emplace(node, dist);
            auto& nextDist = it->second;
            if (!inserted && nextDist <= dist)
            {
                return;
            }
            nextDist = dist;
            push(dist + h(node), node);
        }

        static auto decompose(auto&& edge) -> decltype(auto)
        {
            if constexpr (unitWeights)
            {
                return std::pair<const Node&, Dist>{edge, 1};
            }
            else
            {
                return std::forward<decltype(edge)>(edge);
            }
        }

      public:
        Iterator(SearchRange* range) : range{range} {}

        Iterator(const Iterator&) = delete;
        Iterator(Iterator&&) = default;
        Iterator& operator=(const Iterator&) = delete;
        Iterator& operator=(Iterator&&) = default;
        ~Iterator() = default;

        auto& operator++()
        {
            auto [dist, node] = popHead();
            for (auto&& edge : neighbours(node))
            {
                const auto& [next, len] = decompose(edge);
                relax(next, dist + len);
            }
            advanceHead();
            return *this;
        }

        void operator++(int)
        {
            operator++();
        }

        auto operator*() const
        {
            return head();
        }

        friend bool operator==(const Iterator& it, std::default_sentinel_t /*unused*/)
        {
            return it.empty();
        }
    };

    /**
     * Invalidated if range moves
     */
    auto begin() -> Iterator
    {
        return Iterator{this};
    }

    [[nodiscard]] auto end() const -> std::default_sentinel_t
    {
        return {};
    }
};

// TODO: What should default Map be?
template <typename Node, typename Dist = long, typename Map = std::flat_map<Node, Dist>, typename NeighbourF,
          typename HeuristicF = ZeroHeuristic<Dist>>
auto search(Node start, NeighbourF neighbours, HeuristicF h = {})
{
    return SearchRange<Node, Dist, Map, NeighbourF, HeuristicF>{
        std::move(start),
        std::move(neighbours),
        std::move(h),
    };
}
} // namespace aoc
