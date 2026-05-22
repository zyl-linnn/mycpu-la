#pragma once

#include <array>
#include <cstdint>

namespace mycpu {

class CsrFile {
public:
    std::uint64_t Read(std::uint16_t addr) const;
    void Write(std::uint16_t addr, std::uint64_t value);

private:
    std::array<std::uint64_t, 4096> regs_{};
};

}  // namespace mycpu
