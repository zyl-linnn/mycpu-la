#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace mycpu {

class Uart;

class Memory {
public:
    static constexpr std::uint64_t kUartData = 0x1FE001E0ULL;
    static constexpr std::uint64_t kUartLsr = 0x1FE001E5ULL;
    static constexpr std::uint64_t kDefaultRamBase = 0x1C000000ULL;

    explicit Memory(std::uint64_t size_bytes, std::uint64_t ram_base = kDefaultRamBase);

    void AttachUart(Uart* uart);

    std::uint64_t size_bytes() const;
    std::uint64_t ram_base() const;

    std::uint8_t Load8(std::uint64_t paddr) const;
    std::uint16_t Load16(std::uint64_t paddr) const;
    std::uint32_t Load32(std::uint64_t paddr) const;

    void Store8(std::uint64_t paddr, std::uint8_t value);
    void Store16(std::uint64_t paddr, std::uint16_t value);
    void Store32(std::uint64_t paddr, std::uint32_t value);

    void WriteBytes(std::uint64_t paddr, const std::uint8_t* data, std::size_t len);

private:
    bool IsUart(std::uint64_t paddr) const;
    bool InRam(std::uint64_t paddr, std::size_t width) const;
    std::size_t ToRamOffset(std::uint64_t paddr) const;

    std::vector<std::uint8_t> ram_;
    std::uint64_t ram_base_ = kDefaultRamBase;
    Uart* uart_ = nullptr;
};

}  // namespace mycpu
