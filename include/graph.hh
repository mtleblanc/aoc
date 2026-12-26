#pragma once

#include <algorithm>
#include <cstdint>
#include <exception>
#include <flat_map>
#include <functional>
#include <iterator>
#include <optional>
#include <ranges>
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

template <typename Node, std::integral Dist, size_t initialCapacity> struct OpenAddressHashMap
{
    static constexpr uint8_t Present = 0x80U;
    static constexpr uint8_t Empty = 0x00U;
    static constexpr uint8_t Tombstone = 0x7FU;
    std::vector<std::pair<Node, Dist>> data;
    std::vector<uint8_t> metadata;
    size_t capacity{};
    size_t used{};
    size_t mask{};
    static constexpr auto LoadFactorNumerator = 1;
    static constexpr auto LoadFactorDenominator = 2;

    OpenAddressHashMap(std::initializer_list<std::pair<Node, Dist>> seed)
    {
        for (auto& p : seed)
        {
            insert(std::move(p));
        }
    }

    auto grow() -> void
    {
        if (capacity == 0)
        {
            mask = 0b11;
            rehash(4);
        }
        mask <<= 1;
        mask |= 1;
        rehash(capacity * 2);
    }

    auto rehash(std::size_t size) -> void
    {
        auto newData = std::vector<std::pair<Node, Dist>>(size);
        auto newMetadata = std::vector<uint8_t>(size);
        std::swap(newData, data);
        std::swap(newMetadata, metadata);
        capacity = size;
        used = 0;
        for (auto [i, m] : newMetadata | std::ranges::views::enumerate)
        {
            if (m & Present)
            {
                insert(newData[i]);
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

    auto findSlot(const Node& n, bool stopAtTombstone = false)
    {
        auto h = std::hash<Node>{}(n);
        // NOLINTBEGIN
        h ^= h >> 33;
        h *= 0xff51afd7ed558ccd;
        h ^= h >> 33;
        h *= 0xc4ceb9fe1a85ec53;
        h ^= h >> 33;
        auto slot = (h >> 7) & mask;
        auto h2 = Present | (h & 0x7F);
        // NOLINTEND
        while (true)
        {
            if (metadata[slot] == Empty || (metadata[slot] == Tombstone && stopAtTombstone))
            {
                return std::make_tuple(slot, h2);
            }
            if (metadata[slot] == h2)
            {
                if (data[slot].first == n)
                {
                    return std::make_tuple(slot, h2);
                }
            }
            ++slot;
            if (slot == capacity)
            {
                slot = 0;
            }
        }
    }

    auto isPresent(size_t slot) -> bool
    {
        return metadata[slot] & Present;
    }

    auto insert(std::pair<Node, Dist> p)
    {
        ensureSpaceToAdd();
        auto [slot, h2] = findSlot(p.first, true);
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
        auto [slot, h2] = findSlot(n, true);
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
