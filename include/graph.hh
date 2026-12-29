#pragma once

#include <algorithm>
#include <cassert>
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

    HeapFrontier() = default;
    explicit HeapFrontier(std::initializer_list<std::pair<Dist, Node>> init)
    {
        frontier.assign_range(init);
        std::ranges::make_heap(frontier, std::greater{}, proj);
    }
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

template <typename Node, std::integral Dist, Dist MaxBuckets> struct BucketFrontier
{
    std::vector<std::vector<Node>> buckets;
    HeapFrontier<Node, Dist> heap;
    Dist pivot{};
    Dist cachedDistance{};
    // TODO: cachedDistance should be g (start)
    explicit BucketFrontier(std::pair<Dist, Node> start) : pivot{start.first}
    {
        push(start.first, std::move(start.second));
    }

    [[nodiscard]] auto head() const
    {
        if (!hasBucket(pivot))
        {
            return heap.head();
        }
        return std::make_pair(cachedDistance, std::ref(buckets[pivot].back()));
    }

    [[nodiscard]] auto popHead()
    {
        if (!hasBucket(pivot))
        {
            return heap.popHead();
        }
        auto ret = std::make_pair(cachedDistance, std::move(buckets[pivot].back()));
        buckets[pivot].pop_back();
        return ret;
    }

    auto hasBucket(Dist dist) const
    {
        return dist < static_cast<Dist>(buckets.size());
    }

    auto push(Dist dist, Node node)
    {
        if (dist >= MaxBuckets)
        {
            heap.push(dist, node);
            return;
        }
        if (dist < 0)
        {
            throw std::invalid_argument{"Negative distances unsupported"};
        }
        if (!hasBucket(pivot) || dist < pivot)
        {
            pivot = dist;
        }
        if (!hasBucket(dist))
        {
            buckets.resize(dist + 1);
        }
        buckets[dist].push_back(std::move(node));
    }

    auto advancePivot()
    {
        if (!hasBucket(pivot) || !buckets[pivot].empty())
        {
            return;
        }
        do
        {
            ++pivot;
        } while (hasBucket(pivot) && buckets[pivot].empty());
    }

    auto advanceHead(const auto& g, const auto& h)
    {
        while (true)
        {
            if (hasBucket(pivot) && buckets[pivot].empty())
            {
                buckets[pivot] = {};
            }
            if (!hasBucket(pivot))
            {
                heap.advanceHead(g, h);
                return;
            }
            advancePivot();

            if (!hasBucket(pivot))
            {
                heap.advanceHead(g, h);
                return;
            }
            const auto& next = buckets[pivot].back();
            cachedDistance = g(next);
            if (pivot <= cachedDistance + h(next))
            {
                return;
            }
            std::ignore = popHead();
        }
    }

    [[nodiscard]] auto empty() const
    {
        return !hasBucket(pivot) && heap.empty();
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

    static constexpr auto MaxBuckets = 1000;
    std::conditional_t<usesBfs, BfsTieredFrontier<Node, Dist>, BucketFrontier<Node, Dist, MaxBuckets>> frontier;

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
