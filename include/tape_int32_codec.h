#pragma once

#include <cstdint>

inline void int32_to_le(std::int32_t value, char out[4]) {
    const auto u = static_cast<std::uint32_t>(value);
    out[0] = static_cast<char>(u & 0xFFu);
    out[1] = static_cast<char>((u >> 8) & 0xFFu);
    out[2] = static_cast<char>((u >> 16) & 0xFFu);
    out[3] = static_cast<char>((u >> 24) & 0xFFu);
}

inline std::int32_t int32_from_le(const char in[4]) {
    const auto u = static_cast<std::uint32_t>(static_cast<unsigned char>(in[0]))
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(in[1])) << 8)
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(in[2])) << 16)
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(in[3])) << 24);
    return static_cast<std::int32_t>(u);
}
