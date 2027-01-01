#pragma once

#include <array>
#include <cassert>
#include <climits>
#include <concepts>
#include <cstdint>
#include <cstring>
#include <span>
#include <stdexcept>
#include <string_view>
#include <vector>
namespace aoc
{
namespace
{
// NOLINTBEGIN(*-magic-numbers,*-naming)
// clang-format off
constexpr auto s = std::array<uint32_t, 64>
{ 7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22,  7, 12, 17, 22 ,
  5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20,  5,  9, 14, 20 ,
  4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23,  4, 11, 16, 23 ,
  6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21,  6, 10, 15, 21 };

constexpr auto K = std::array<uint32_t, 64>
{0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
 0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
 0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
 0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
 0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
 0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
// clang-format on

constexpr std::array<uint32_t, 4> initialState = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};

template <size_t L> struct Uint32Vector
{
    // NOLINTNEXTLINE(*-using)
    typedef uint32_t type __attribute__((vector_size(L * 4)));
};

using Digest = std::array<uint8_t, 16>;
using DigestHex = std::array<char, 32>;
constexpr auto ChunkSize = 512UZ / CHAR_BIT;
constexpr auto MaxSingleBlockBytes = (512UZ - 65UZ) / CHAR_BIT;

struct MessageProgress
{
    std::string_view message;
    size_t index{};
    size_t originalSize{};
    bool inProgress{};
    bool needsPadding{};
    bool skip{};
};

constexpr uint32_t partialBytesAnd1Pad(std::string_view v)
{
    return (v.size() > 0 ? (static_cast<uint8_t>(v[0]) << CHAR_BIT * 0) : 0) |
           (v.size() > 1 ? (static_cast<uint8_t>(v[1]) << CHAR_BIT * 1) : 0) |
           (v.size() > 2 ? (static_cast<uint8_t>(v[2]) << CHAR_BIT * 2) : 0) | (0x80U << v.size() * CHAR_BIT);
}

template <size_t Lanes> struct SimdMd5
{
    using Vec = Uint32Vector<Lanes>::type;
    using State = std::array<Vec, 4>;
    using StateHex = std::array<Vec, 8>;
    using Chunk = std::array<Vec, 16>;

    constexpr static auto leftrotate(Vec F, uint32_t s)
    {
        return (F << s) | (F >> (32 - s));
    }

    constexpr static auto initialStateBroadcast = []
    {
        auto state = State{};
        for (auto i = 0; i < 4; ++i)
        {
            state[i] = Vec{} + initialState[i];
        }
        return state;
    }();

    constexpr static auto md5Round(Chunk& M, State& state)
    {
        auto& a0 = state[0];
        auto& b0 = state[1];
        auto& c0 = state[2];
        auto& d0 = state[3];
        auto A = a0;
        auto B = b0;
        auto C = c0;
        auto D = d0;
        for (auto i = 0; i < 64; ++i)
        {
            auto F = Vec{};
            auto g = uint32_t{};
            if (i < 16)
            {
                F = (B & C) | (~B & D);
                g = i;
            }
            else if (i < 32)
            {
                F = (D & B) | (~D & C);
                g = (5 * i + 1) % 16;
            }
            else if (i < 48)
            {
                F = B ^ C ^ D;
                g = (3 * i + 5) % 16;
            }
            else
            {
                F = C ^ (B | ~D);
                g = (7 * i) % 16;
            }
            F = F + A + K[i] + M[g];
            A = D;
            D = C;
            C = B;
            B = B + leftrotate(F, s[i]);
        }
        a0 = a0 + A;
        b0 = b0 + B;
        c0 = c0 + C;
        d0 = d0 + D;
    }

    constexpr static auto nibblesToChars(Vec v)
    {
        auto letters = ((v + 0x06060606U) & 0x10101010U) >> 4;
        return v + 0x30303030U + letters * 39;
    }

    constexpr static auto lowChars(Vec v)
    {
        auto nibbles = (v & 0xF) << 8 | (v & 0xF0) >> 4 | (v & 0xF00) << 16 | (v & 0xF000) << 4;
        return nibblesToChars(nibbles);
    }

    constexpr static auto highChars(Vec v)
    {
        return lowChars(v >> 16);
    }

    constexpr static auto stateHex(const State& state)
    {
        auto ret = StateHex{};
        for (auto i = 0UZ; i < 4UZ; ++i)
        {
            ret[2 * i] = lowChars(state[i]);
            ret[2 * i + 1] = highChars(state[i]);
        }
        return ret;
    }

    static auto loadSingleBlock(std::string_view v, Chunk& M, size_t lane)
    {
        const auto origSize = v.size();
        assert(v.size() < MaxSingleBlockBytes);
        auto i = 0U;
        for (; i < origSize / 4; ++i)
        {
            uint32_t x{};
            std::memcpy(&x, v.data(), 4);
            v = v.substr(4);
            M[i][lane] = x;
        }
        M[i][lane] = partialBytesAnd1Pad(v);
        M[14][lane] = (origSize * CHAR_BIT) & 0xFFFFFFFF;
        M[15][lane] = (origSize * CHAR_BIT) >> 32;
    }

    template <size_t size>
        requires(size < MaxSingleBlockBytes)
    static auto loadSingleBlockSized(std::string_view v, Chunk& M, size_t lane)
    {
        assert(v.size() == size);
        auto i = 0U;
        for (; i < size / 4; ++i)
        {
            uint32_t x{};
            std::memcpy(&x, v.data(), 4);
            v = v.substr(4);
            M[i][lane] = x;
        }
        M[i][lane] = partialBytesAnd1Pad(v);
        M[14][lane] = (size * CHAR_BIT) & 0xFFFFFFFF;
        M[15][lane] = (size * CHAR_BIT) >> 32;
    }

    template <size_t Len, typename Out, size_t OutLen>
        requires(OutLen * sizeof(Out) == Len * sizeof(uint32_t))
    static auto writeLane(const std::array<Vec, Len>& src, size_t lane, std::array<Out, OutLen>& dst)
    {
        for (auto i = 0U; i < src.size(); ++i)
        {
            auto x = src[i][lane];
            std::memcpy(&dst[i * sizeof(uint32_t) / sizeof(Out)], &x, sizeof(uint32_t));
        }
    }

    template <typename Out>
        requires(std::same_as<Out, Digest> || std::same_as<Out, DigestHex>)
    static auto md5SingleBlocks(std::span<std::string_view> messages, std::span<Out> out)
    {
        if (out.size() < messages.size())
        {
            throw std::invalid_argument{"Out span smaller than input span"};
        }
        auto M = Chunk{};
        auto state = State{};
        while (!messages.empty())
        {
            state = initialStateBroadcast;
            for (auto lane = 0U; lane < std::min(messages.size(), Lanes); ++lane)
            {
                loadSingleBlock(messages[lane], M, lane);
            }
            md5Round(M, state);
            if constexpr (std::same_as<Out, Digest>)
            {
                for (auto lane = 0U; lane < std::min(messages.size(), Lanes); ++lane)
                {
                    writeLane(state, lane, out[lane]);
                }
            }
            else
            {
                auto hexes = stateHex(state);
                for (auto lane = 0U; lane < std::min(messages.size(), Lanes); ++lane)
                {
                    writeLane(hexes, lane, out[lane]);
                }
            }
            messages = messages.subspan(Lanes);
            out = out.subspan(Lanes);
        }
    }

    static auto md5(std::span<std::string_view> messages, std::span<Digest> out = {})
    {
        constexpr auto BlockLength = 16;
        auto state = State{};
        auto ret = std::vector<Digest>{};
        if (!out.empty() && out.size() < messages.size())
        {

            throw std::invalid_argument{"Out span smaller than input span"};
        }
        if (out.empty())
        {
            ret.resize(messages.size());
            out = ret;
        }
        auto nextIndex = 0U;
        std::array<MessageProgress, Lanes> messageProgresses{};
        auto active = Lanes;
        while (active)
        {
            auto M = Chunk{};
            for (auto lane = 0U; lane < Lanes; ++lane)
            {
                auto& mp = messageProgresses[lane];
                if (!mp.inProgress && !mp.skip)
                {
                    if (nextIndex >= messages.size())
                    {
                        mp.skip = true;
                        --active;
                        continue;
                    }
                    mp = {};
                    mp.inProgress = true;
                    mp.index = nextIndex;
                    mp.message = messages[nextIndex];
                    mp.originalSize = mp.message.size() * CHAR_BIT;
                    for (auto i = 0; i < 4; ++i)
                    {
                        state[i][lane] = initialState[i];
                    }
                    ++nextIndex;
                }
                for (auto i = 0; i < BlockLength; ++i)
                {
                    if (mp.message.size() >= sizeof(uint32_t))
                    {
                        uint32_t x{};
                        std::memcpy(&x, mp.message.data(), sizeof(uint32_t));
                        M[i][lane] = x;
                        mp.message = mp.message.substr(sizeof(uint32_t));
                        mp.needsPadding = mp.message.empty();
                    }
                    else if (!mp.message.empty())
                    {
                        auto x = partialBytesAnd1Pad(mp.message);
                        M[i][lane] = x;
                        mp.message = {};
                    }
                    else if (mp.needsPadding)
                    {
                        M[i][lane] = 0x80;
                        mp.needsPadding = false;
                    }
                    else if (mp.inProgress && i + 1 < BlockLength)
                    {
                        M[BlockLength - 2][lane] = mp.originalSize & 0xFFFFFFFF;
                        M[BlockLength - 1][lane] = mp.originalSize >> 32;
                        mp.inProgress = false;
                        break;
                    }
                }
            }
            md5Round(M, state);
            for (auto lane = 0U; lane < Lanes; ++lane)
            {
                auto& mp = messageProgresses[lane];
                if (mp.inProgress || mp.skip)
                {
                    continue;
                }
                for (auto i = 0; i < 4; ++i)
                {
                    auto x = state[i][lane];
                    std::memcpy(&out[mp.index][i * sizeof(uint32_t)], &x, sizeof(uint32_t));
                }
                if (nextIndex >= messages.size())
                {
                    mp.skip = true;
                    --active;
                }
            }
        }
        return ret;
    }
};
} // namespace

template <size_t Lanes = 16> auto md5SingleBlocks(std::span<std::string_view> messages, std::span<DigestHex> out)
{
    return SimdMd5<Lanes>::md5SingleBlocks(messages, out);
}
template <size_t Lanes = 16> auto md5SingleBlocks(std::span<std::string_view> messages, std::span<Digest> out)
{
    return SimdMd5<Lanes>::md5SingleBlocks(messages, out);
}

// NOLINTEND(*-magic-numbers,*-naming)
} // namespace aoc
