#pragma once

#include "util.hh"
#include <algorithm>
#include <array>
#include <bit>
#include <cassert>
#include <functional>

namespace aoc
{
using std::size_t;
template <typename T, size_t N> struct InPlaceVector
{
    std::array<T, N> data{};
    size_t count{};

    using iterator = T*;
    using const_iterator = const T*;
    using size_type = size_t;
    using difference_type = std::ptrdiff_t;

    [[nodiscard]] constexpr auto size() const
    {
        return count;
    }

    // NOLINTNEXTLINE
    constexpr auto push_back(const T& t)
    {
        assert(count < N);
        data[count++] = t;
    }

    // NOLINTNEXTLINE
    constexpr auto push_back(T&& t)
    {
        assert(count < N);
        data[count++] = std::move(t);
    }

    // NOLINTNEXTLINE
    constexpr auto pop_back()
    {
        assert(count > 0);
        --count;
    }

    constexpr auto&& operator[](this auto&& self, size_t i)
    {
        return std::forward_like<decltype(self)>(self.data[i]);
    }

    constexpr auto begin(this auto&& self)
    {
        return self.data.data();
    }

    constexpr auto end(this auto&& self)
    {
        return std::next(self.data.data(), self.count);
    }

    constexpr auto operator==(const InPlaceVector<T, N>& o) const
    {
        return rg::equal(*this, o);
    }
};

template <typename T>
concept Hashable = requires(const T& t) {
    { std::hash<T>{}(t) } -> std::convertible_to<std::size_t>;
};
} // namespace aoc

template <typename T, size_t N>
    requires aoc::Hashable<T>
struct std::hash<aoc::InPlaceVector<T, N>>
{
    size_t operator()(const aoc::InPlaceVector<T, N>& vec) const
    {
        constexpr auto Rotation = 13U;
        return std::ranges::fold_left(vec, 0UZ, [](size_t acc, const T& next)
                                      { return std::rotl(acc, Rotation) ^ std::hash<T>{}(next); });
    }
};
