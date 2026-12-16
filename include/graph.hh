
#include <flat_map>
#include <ranges>
namespace aoc
{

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

    auto res = std::make_tuple(Node{}, Dist{}, Map{{start, Dist{}}});
    auto& [target, targetDistance, g] = res;
    auto frontier = std::vector{std::make_pair(h(start), start)};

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
