#include "aoc.hh"
#include "graph.hh"
#include "map.hh"
#include <iostream>
#include <scn/scan.h>

/* https://adventofcode.com/2015/day/22
 */
namespace aoc
{
constexpr size_t Y = 2015;
constexpr size_t D = 22;
using Solution = Solution_t<Y, D>;

namespace
{
// Plenty fast enough with 32 bit values. Older version examined far more states instead of recording visited, so struct
// size mattered more.  If reducing sizes, implicit padding breaks the hash so explicit 0 padding fields may need to be
// added
using stat_t = int;
using resource_t = int;

constexpr resource_t PlayerHealth = 50;
constexpr resource_t PlayerMana = 500;
constexpr resource_t RechargeMana = 101;
constexpr resource_t ShieldArmor = 7;

struct ManaCost
{
    static constexpr resource_t MagicMissile = 53;
    static constexpr resource_t Drain = 73;
    static constexpr resource_t Shield = 113;
    static constexpr resource_t Poison = 173;
    static constexpr resource_t Recharge = 229;
};

struct Damage
{
    static constexpr resource_t MagicMissile = 4;
    static constexpr resource_t Drain = 2;
    static constexpr resource_t Poision = 3;
};

struct Duration
{
    static constexpr stat_t Shield = 6;
    static constexpr stat_t Poison = 6;
    static constexpr stat_t Recharge = 5;
};

// Represents the stats immediately before or after casting a spell, specifically the state is after
// start of player's turn health degeneration and effects
// Given a state before casting a spell, magicMissile(), etc returns a state immediately after casting
// Given a state immediately after casting, advanceToNextDecision() gives the state the following turn before the player
// casts
template <resource_t Degen> struct State
{
    resource_t playerHealth{PlayerHealth};
    resource_t playerMana{PlayerMana};
    resource_t bossHealth{};
    stat_t shieldTicks{};
    stat_t rechargeTicks{};
    stat_t poisonTicks{};

    State(resource_t bossHealth) : bossHealth{bossHealth} {};

    State() = default;
    bool operator==(const State&) const = default;

    [[nodiscard]] bool won() const
    {
        return bossHealth <= 0;
    }

    [[nodiscard]] bool lost() const
    {
        return playerHealth <= 0;
    }

    [[nodiscard]] auto nextStates(resource_t bossDamage) const
    {
        auto ret = std::vector<std::tuple<State<Degen>, resource_t>>{};
        auto doIfAlive = [&](auto next, resource_t mana)
        {
            next.advanceToNextDecision(bossDamage);

            if (!next.lost())
            {
                ret.emplace_back(next, mana);
            }
        };
        doIfAlive(magicMissile(), ManaCost::MagicMissile);
        doIfAlive(drain(), ManaCost::Drain);
        if (!shieldTicks)
        {
            doIfAlive(shield(), ManaCost::Shield);
        }
        if (!rechargeTicks)
        {
            doIfAlive(recharge(), ManaCost::Recharge);
        }
        if (!poisonTicks)
        {
            doIfAlive(poison(), ManaCost::Poison);
        }
        return ret;
    }

    void applyEffects()
    {
        if (poisonTicks)
        {
            --poisonTicks;
            bossHealth -= Damage::Poision;
        }
        if (rechargeTicks)
        {
            --rechargeTicks;
            playerMana += RechargeMana;
        }
        if (shieldTicks)
        {
            --shieldTicks;
        }
    }

    void advanceToNextDecision(resource_t bossDamage)
    {
        applyEffects();
        if (bossHealth <= 0)
        {
            return;
        }
        playerHealth -= (shieldTicks ? std::max(1, bossDamage - ShieldArmor) : bossDamage);
        applyEffects();
        playerHealth -= Degen;
    }

    bool spend(resource_t mana)
    {
        playerMana -= mana;
        if (playerMana < 0)
        {
            playerHealth = 0;
            return false;
        }
        return true;
    }

    [[nodiscard]] State magicMissile() const
    {
        State next = *this;
        if (next.spend(ManaCost::MagicMissile))
        {
            next.bossHealth -= Damage::MagicMissile;
        }
        return next;
    }

    [[nodiscard]] State drain() const
    {
        State next = *this;
        if (next.spend(ManaCost::Drain))
        {
            next.bossHealth -= Damage::Drain;
            next.playerHealth += Damage::Drain;
        }
        return next;
    }

    [[nodiscard]] State shield() const
    {
        State next = *this;
        if (next.spend(ManaCost::Shield))
        {
            next.shieldTicks = Duration::Shield;
        }
        return next;
    }

    [[nodiscard]] State recharge() const
    {
        State next = *this;
        if (next.spend(ManaCost::Recharge))
        {
            next.rechargeTicks = Duration::Recharge;
        }
        return next;
    }

    [[nodiscard]] State poison() const
    {
        State next = *this;
        if (next.spend(ManaCost::Poison))
        {
            next.poisonTicks = Duration::Poison;
        }
        return next;
    }
};

template <resource_t Degen> long optimize(State<Degen> g, resource_t bossDamage)
{
    g.playerHealth -= Degen;
    auto neighbours = [=](auto state) { return state.nextStates(bossDamage); };
    auto dijkstra = search<State<Degen>, resource_t, OpenAddressHashMap<State<Degen>, resource_t>>(g, neighbours);
    auto optimal = std::ranges::find_if(dijkstra, [](const auto& p) { return std::get<1>(p).won(); });
    if (optimal == dijkstra.end())
    {
        throw std::invalid_argument{"No solution found"};
    }
    return std::get<0>(*optimal);
}
} // namespace

template <> Solution solve<Y, D>(std::istream& input)
{
    auto [hp, damage] = scn::scan<resource_t, stat_t>(slurp(input), "Hit Points: {}\nDamage: {}\n")->values();
    return {optimize<0>({hp}, damage), optimize<1>({hp}, damage)};
}
} // namespace aoc

template <aoc::resource_t Degen> struct std::hash<aoc::State<Degen>>
{
    constexpr std::size_t operator()(const aoc::State<Degen>& s)
    {
        using T = aoc::State<Degen>;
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
