#pragma once

#include <bitset>
#include <cassert>
#include <charconv>
#include <ctre.hpp>
#include <iomanip>
#include <ios>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#define FWD(x) std::forward<decltype(x)>(x)

// Place after the #includes of a file to compile that file's own functions at -O0 for
// step-through debugging; std/ranges templates from the headers above stay optimized.
#if defined(__clang__)
#define AOC_OPTIMIZE_OFF _Pragma("clang optimize off")
#elif defined(__GNUC__)
#define AOC_OPTIMIZE_OFF _Pragma("GCC optimize(\"O0\")")
#else
#define AOC_OPTIMIZE_OFF
#endif

namespace aoc
{
namespace vw = std::views;
namespace rg = std::ranges;

constexpr inline auto lt = std::less<>{};
constexpr inline auto gt = std::greater<>{};
constexpr inline auto plus = std::plus<>{};
constexpr inline auto times = std::multiplies<>{};
constexpr inline auto eq = std::equal_to<>{};
constexpr inline auto toVec = std::ranges::to<std::vector>();
template <size_t N> constexpr inline auto project = [](const auto& t) { return std::get<N>(t); };

// TODO: make this work for more than just ptrdiff_t
template <std::integral T = int> constexpr T narrow(ptrdiff_t n)
{
    assert(n <= static_cast<ptrdiff_t>(std::numeric_limits<T>::max()) &&
           n >= static_cast<ptrdiff_t>(std::numeric_limits<T>::min()));
    return static_cast<T>(n);
}

constexpr auto isize = [](const auto& r) { return narrow<int>(std::ssize(r)); };

constexpr auto findAllIndicesIf(auto&& rng, auto&& pred)
{
    return vw::enumerate(FWD(rng)) |
           vw::filter([pred = FWD(pred)](auto indexed) { return pred(std::get<1>(indexed)); }) | vw::keys;
}

constexpr auto findAllIndices(auto&& rng, auto&& val)
{
    return findAllIndicesIf(FWD(rng), [val = FWD(val)](const auto& elem) { return elem == val; });
}

template <rg::viewable_range R>
    requires rg::forward_range<R> && std::copyable<vw::all_t<R>>
constexpr auto pairs(R&& r)
{
    using Ref = rg::range_reference_t<vw::all_t<R>>;
    auto base = vw::all(FWD(r));
    return base | vw::enumerate |
           vw::transform(
               [base](auto indexed) mutable
               {
                   return base | vw::drop(std::get<0>(indexed) + 1) |
                          vw::transform([indexed](auto&& e2)
                                        { return std::tuple<Ref, Ref>{std::get<1>(indexed), FWD(e2)}; });
               }) |
           vw::join;
}

// return positive remainder
// precondition p > 0
constexpr auto mod(auto n, auto p)
{
    return (n % p + p) % p;
}

// return positive remainder and floor quotient
// precondition p > 0
constexpr auto divmod(auto n, auto p)
{
    auto q = n / p;
    auto r = n % p;
    if (r < 0)
    {
        r += p;
        --q;
    }
    return std::make_pair(q, r);
}

inline std::string_view trim(std::string_view s)
{
    auto start = s.find_first_not_of(" \t\n\r");
    if (start == std::string_view::npos)
    {
        return {};
    }
    auto end = s.find_last_not_of(" \t\n\r");
    return s.substr(start, end - start + 1);
}

inline std::string toHex(const auto& n, int padding = 0)
{
    std::ostringstream ss;
    ss << std::setfill('0') << std::setw(padding) << std::hex << n;
    return ss.str();
}

template <size_t BITS> inline std::string toBin(const auto& n)
{
    return std::bitset<BITS>(n).to_string();
}

template <typename T = int> T toNum(std::string_view sv)
{
    T val{};
    std::from_chars(sv.begin(), sv.end(), val);
    return val;
}

template <typename T = int> inline std::vector<T> readNumbers(std::string_view s)
{
    static auto constexpr NUMS = ctll::fixed_string(R"((-?\d+))");
    auto v = ctre::search_all<NUMS>(s) |
             std::views::transform([](auto m) { return m.template get<1>().template to_number<T>(); });
    return std::ranges::to<std::vector>(v);
}
} // namespace aoc
