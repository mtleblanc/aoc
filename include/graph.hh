#pragma once

#include <algorithm>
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

// Not a view on purpose.  Copies aren't cheap
template <typename Node, typename Dist, typename Map, typename NeighbourF, typename HeuristicF> struct SearchRange
{
    using Edge = std::remove_cvref_t<std::ranges::range_reference_t<std::invoke_result_t<NeighbourF&, const Node&>>>;
    static constexpr bool unitWeights = std::same_as<Edge, Node>;

    Map g;
    MoveableBox<NeighbourF> neighbours;
    MoveableBox<HeuristicF> h;
    bool finished{};

    std::vector<std::pair<Dist, Node>> frontier;
    std::pair<Dist, Node> current;

    SearchRange() = default;
    SearchRange(Node start, NeighbourF neighbours, HeuristicF h)
        : g{{start, {}}}, neighbours{std::move(neighbours)}, h{std::move(h)}, current{{}, std::move(start)}
    {
    }

    struct Iterator
    {
        using iterator_concept = std::input_iterator_tag;
        using difference_type = std::ptrdiff_t;
        using value_type = std::pair<Dist, Node>;

        SearchRange* range;

        Iterator(SearchRange* range) : range{range} {}

        Iterator(const Iterator&) = delete;
        Iterator(Iterator&&) = default;
        Iterator& operator=(const Iterator&) = delete;
        Iterator& operator=(Iterator&&) = default;
        ~Iterator() = default;

        auto& operator++()
        {
            constexpr auto proj = [](const auto& pair) { return pair.first; };

            const auto [dist, cur] = range->current;

            for (auto&& edge : std::invoke(*range->neighbours, cur))
            {
                const auto& [next, len] = [&]() -> decltype(auto)
                {
                    if constexpr (unitWeights)
                    {
                        return std::pair<const Node&, Dist>{edge, 1};
                    }
                    else
                    {
                        return std::forward<decltype(edge)>(edge);
                    }
                }();
                const auto distN = dist + len;
                auto [it, inserted] = range->g.try_emplace(next, distN);
                auto& nextDist = it->second;
                if (inserted || nextDist > distN)
                {
                    nextDist = distN;
                    range->frontier.emplace_back(distN + std::invoke(*range->h, next), next);
                    std::ranges::push_heap(range->frontier, std::greater{}, proj);
                }
            }

            while (!range->frontier.empty())
            {
                std::ranges::pop_heap(range->frontier, std::greater{}, proj);
                range->current = std::move(range->frontier.back());
                range->frontier.pop_back();
                range->current.first -= std::invoke(*range->h, range->current.second);
                if (range->current.first == range->g.at(range->current.second))
                {
                    return *this;
                }
            }
            range->finished = true;
            return *this;
        }

        void operator++(int)
        {
            operator++();
        }

        const auto& operator*() const
        {
            return range->current;
        }

        friend bool operator==(const Iterator& it, std::default_sentinel_t /*unused*/)
        {
            return it.range->finished;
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

template <typename Dist> struct ZeroHeuristic
{
    constexpr static auto operator()(const auto& /*unused*/)
    {
        return Dist{};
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
