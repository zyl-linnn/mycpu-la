#pragma once

#include <cstdint>

namespace mycpu {

inline std::uint64_t MaskBits(std::uint64_t value, int low, int width) {
    if (width <= 0 || width >= 64) {
        return value >> low;
    }
    const std::uint64_t mask = ((1ULL << width) - 1ULL);
    return (value >> low) & mask;
}

inline std::int64_t SignExtend(std::uint64_t value, int bits) {
    const std::uint64_t sign = 1ULL << (bits - 1);
    const std::uint64_t mask = (1ULL << bits) - 1ULL;
    value &= mask;
    return (value ^ sign) - sign;
}

}  // namespace mycpu
