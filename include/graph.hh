#pragma once

#include <flat_map>
#include <generator>
#include <iterator>
#include <ranges>
namespace aoc
{

template <typename Node, typename Dist = long, typename Map = std::flat_map<Node, Dist>,
          typename NeighbourF, typename HeuristicF = decltype([](auto) { return Dist{}; })>
auto search(Node start, NeighbourF neighbours, HeuristicF h = {})
    -> std::generator<std::pair<Node, Dist>>
{
    using Edge = std::remove_cvref_t<
        std::ranges::range_reference_t<std::invoke_result_t<const NeighbourF&, const Node&>>>;
    constexpr bool unitWeights = std::same_as<Edge, Node>;

    constexpr auto proj = [](const auto& pair) { return pair.first; };

    auto frontier = std::vector{std::make_pair(std::invoke(h, start), start)};
    auto res = std::make_tuple(Node{}, Dist{}, Map{{std::move(start), Dist{}}});
    auto& [target, targetDistance, g] = res;

    while (!frontier.empty())
    {
        std::ranges::pop_heap(frontier, std::greater{}, proj);
        const auto [f, cur] = std::move(frontier.back());
        frontier.pop_back();

        const auto dist = g.at(cur);

        // lazy deletion
        if (f > dist + std::invoke(h, cur))
        {
            continue;
        }

        co_yield {cur, dist};

        for (auto&& edge : neighbours(cur))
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
            auto [it, inserted] = g.try_emplace(next, distN);
            auto& nextDist = it->second;
            if (inserted || nextDist > distN)
            {
                nextDist = distN;
                frontier.emplace_back(distN + std::invoke(h, next), next);
                std::ranges::push_heap(frontier, std::greater{}, proj);
            }
        }
    }
}

template <typename Node, typename Dist, typename Map, typename NeighbourF, typename HeuristicF>
struct SearchView : std::ranges::view_interface<SearchView<Node, Dist, Map, NeighbourF, HeuristicF>>
{
    using Edge = std::remove_cvref_t<
        std::ranges::range_reference_t<std::invoke_result_t<const NeighbourF&, const Node&>>>;
    static constexpr bool unitWeights = std::same_as<Edge, Node>;

    Map g;
    NeighbourF neighbours;
    HeuristicF h;

    std::vector<std::pair<Dist, Node>> frontier;
    std::pair<Dist, Node> current;

    SearchView() = default;
    SearchView(Node start, NeighbourF neighbours, HeuristicF h)
        : g{{start, {}}}, neighbours{std::move(neighbours)}, h{std::move(h)},
          current{{}, std::move(start)}
    {
    }

    struct Iterator
    {
        using iterator_concept = std::input_iterator_tag;
        using difference_type = std::ptrdiff_t;
        using value_type = std::pair<Dist, Node>;

        SearchView* view;
        bool finished{};

        Iterator(SearchView* view) : view{view} {}

        Iterator(const Iterator&) = delete;
        Iterator(Iterator&&) = default;
        Iterator& operator=(const Iterator&) = delete;
        Iterator& operator=(Iterator&&) = default;
        ~Iterator() = default;

        auto& operator++()
        {
            constexpr auto proj = [](const auto& pair) { return pair.first; };

            const auto [dist, cur] = view->current;

            for (auto&& edge : view->neighbours(cur))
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
                auto [it, inserted] = view->g.try_emplace(next, distN);
                auto& nextDist = it->second;
                if (inserted || nextDist > distN)
                {
                    nextDist = distN;
                    view->frontier.emplace_back(distN + std::invoke(view->h, next), next);
                    std::ranges::push_heap(view->frontier, std::greater{}, proj);
                }
            }

            while (!view->frontier.empty())
            {
                std::ranges::pop_heap(view->frontier, std::greater{}, proj);
                view->current = std::move(view->frontier.back());
                view->frontier.pop_back();
                view->current.first -= std::invoke(view->h, view->current.second);
                if (view->current.first == view->g.at(view->current.second))
                {
                    return *this;
                }
            }
            finished = true;
            return *this;
        }

        void operator++(int)
        {
            operator++();
        }

        auto& operator*() const
        {
            return view->current;
        }

        friend bool operator==(const Iterator& it, std::default_sentinel_t /*unused*/)
        {
            return it.finished;
        }
    };

    auto begin() -> Iterator
    {
        return Iterator{this};
    }

    [[nodiscard]] auto end() const -> std::default_sentinel_t
    {
        return {};
    }
};

template <typename Node, typename Dist = long, typename Map = std::flat_map<Node, Dist>,
          typename NeighbourF, typename HeuristicF = decltype([](auto) { return Dist{}; })>

auto searchRange(Node start, NeighbourF neighbours, HeuristicF h = {})
{
    return SearchView<Node, Dist, Map, NeighbourF, HeuristicF>{
        start,
        neighbours,
        h,
    };
}

template <typename Node, typename Dist = long, typename Map = std::flat_map<Node, Dist>,
          typename NeighbourF>
auto dijkstraFromGenerator(Node start, NeighbourF&& neighbours)
{
    return search<Node, Dist, Map>(start, std::forward<NeighbourF&&>(neighbours)) |
           std::ranges::to<Map>();
}

template <typename Node, typename Dist = long, typename Map = std::flat_map<Node, Dist>,
          typename NeighbourF, typename TargetF = decltype([](auto) { return false; }),
          typename HeuristicF = decltype([](auto) { return Dist{}; })>
auto aStar(Node start, const NeighbourF& neighbours, const TargetF isTarget = {},
           const HeuristicF& h = {})
{
    using Edge = std::remove_cvref_t<
        std::ranges::range_reference_t<std::invoke_result_t<const NeighbourF&, const Node&>>>;
    constexpr bool unitWeights = std::same_as<Edge, Node>;

    constexpr auto proj = [](const auto& pair) { return pair.first; };

    auto frontier = std::vector{std::make_pair(h(start), start)};
    auto res = std::make_tuple(Node{}, Dist{}, Map{{std::move(start), Dist{}}});
    auto& [target, targetDistance, g] = res;

    while (!frontier.empty())
    {
        std::ranges::pop_heap(frontier, std::greater{}, proj);
        const auto [f, cur] = std::move(frontier.back());
        frontier.pop_back();

        const auto dist = g.at(cur);

        if (isTarget(cur))
        {
            target = cur;
            targetDistance = dist;
            return res;
        }

        // lazy deletion
        if (f > dist + h(cur))
        {
            continue;
        }

        for (auto&& edge : neighbours(cur))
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
            auto [it, inserted] = g.try_emplace(next, distN);
            auto& nextDist = it->second;
            if (inserted || nextDist > distN)
            {
                nextDist = distN;
                frontier.emplace_back(distN + h(next), next);
                std::ranges::push_heap(frontier, std::greater{}, proj);
            }
        }
    }
    return res;
}

template <typename Node, typename Dist = long, typename Map = std::flat_map<Node, Dist>,
          typename NeighbourF>
auto dijkstra(Node start, const NeighbourF& neighbours)

{
    return std::get<2>(aStar<Node, Dist, Map>(start, neighbours));
}

} // namespace aoc
