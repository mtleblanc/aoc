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

    [[nodiscard]] constexpr auto& operator[](this auto&& self, CoordT coord)
    {
        return self.entries[std::get<0>(coord) * self.w + std::get<1>(coord)];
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

    [[nodiscard]] constexpr auto coord(auto i) const
    {
        return CoordT{narrow(i / h), narrow(i % h)};
    }

    constexpr auto coordOf(const CharT& val) -> std::optional<CoordT>
    {
        auto it = rg::find(entries, val);
        if (it == entries.end())
        {
            return {};
        }
        auto d = rg::distance(entries.begin(), it);
        return coord(d);
    }
};

} // namespace aoc
