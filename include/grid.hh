#pragma once

#include "util.hh"
#include <vector>
namespace aoc
{

auto isRectangular(const auto& r)
{
    auto sizes = r | vw::transform(rg::size);
    return rg::adjacent_find(sizes, rg::not_equal_to{}) == sizes.end();
}

struct Grid
{
    using CharT = char;
    using IndexT = int;
    using CoordT = std::pair<IndexT, IndexT>;

  private:
    std::vector<CharT> entries;
    IndexT h{};
    IndexT w{};

  public:
    constexpr Grid(const std::vector<std::string>& source)
        : entries{std::from_range, source | vw::join}, h{isize(source)},
          w{h > 0 ? isize(source.front()) : 0}
    {
        if (!isRectangular(source))
        {
            throw std::invalid_argument{"Source is not rectangular"};
        }
    }

    constexpr Grid(const std::vector<std::string>& source, CharT borderCharacter)
        : h{isize(source) + 2}, w{h > 2 ? isize(source.front()) + 1 : 1}
    {

        if (!isRectangular(source))
        {
            throw std::invalid_argument{"Source is not rectangular"};
        }
        if (source.empty())
        {
            entries.push_back(borderCharacter);
            h = 1;
            return;
        }
        entries.reserve(static_cast<long>(h) * w);
        entries.append_range(vw::repeat(borderCharacter) | vw::take(w));
        for (const auto& row : source)
        {
            entries.append_range(row);
            entries.push_back(borderCharacter);
        }
        entries.append_range(vw::repeat(borderCharacter) | vw::take(w));
    }

    [[nodiscard]] constexpr auto& operator[](this auto&& self, CoordT coord)
    {
        return self.entries[self.index(coord)];
    }

    [[nodiscard]] constexpr auto& operator[](this auto&& self, IndexT index)
    {
        return self.entries[index];
    }

    [[nodiscard]] constexpr auto isInBounds(CoordT coord) const
    {
        auto [y, x] = coord;
        return y >= 0 && y < h && x >= 0 && x < w;
    }

    [[nodiscard]] constexpr auto size() const
    {
        return entries.size();
    }

    [[nodiscard]] constexpr auto empty() const
    {
        return entries.empty();
    }

    [[nodiscard]] constexpr auto height() const noexcept
    {
        return h;
    }

    [[nodiscard]] constexpr auto width() const noexcept
    {
        return w;
    }

    [[nodiscard]] constexpr auto begin(this auto&& self)
    {
        return self.entries.begin();
    }

    [[nodiscard]] constexpr auto end() const
    {
        return entries.end();
    }

    [[nodiscard]] constexpr auto coords() const
    {
        return vw::cartesian_product(vw::iota(0, h), vw::iota(0, w)) |
               vw::transform([](auto c) -> CoordT { return c; });
    }

    [[nodiscard]] constexpr auto enumerateWithCoords(this auto&& self)
    {
        return vw::zip(self.coords(), self);
    }

    [[nodiscard]] constexpr auto coord(auto i) const
    {
        return CoordT{narrow(i / w), narrow(i % w)};
    }

    [[nodiscard]] constexpr auto index(CoordT coord) const
    {
        auto [y, x] = coord;
        return y * w + x;
    }

    [[nodiscard]] constexpr auto indexOf(const CharT& val) const -> std::optional<IndexT>
    {
        auto it = rg::find(entries, val);
        if (it == entries.end())
        {
            return {};
        }
        return rg::distance(entries.begin(), it);
    }

    [[nodiscard]] constexpr auto coordOf(const CharT& val) const -> std::optional<CoordT>
    {
        return indexOf(val).transform([&](auto i) { return coord(i); });
    }
};

} // namespace aoc
