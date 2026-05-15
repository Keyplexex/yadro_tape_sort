#pragma once

#include <cstdint>

inline void encode_int32_le(std::int32_t value, char* out) {
    const auto u = static_cast<std::uint32_t>(value);
    out[0] = static_cast<char>(u & 0xFFu);
    out[1] = static_cast<char>((u >> 8) & 0xFFu);
    out[2] = static_cast<char>((u >> 16) & 0xFFu);
    out[3] = static_cast<char>((u >> 24) & 0xFFu);
}

inline std::int32_t decode_int32_le(const char* in) {
    const std::uint32_t u = static_cast<unsigned char>(in[0])
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(in[1])) << 8)
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(in[2])) << 16)
        | (static_cast<std::uint32_t>(static_cast<unsigned char>(in[3])) << 24);
    return static_cast<std::int32_t>(u);
}
