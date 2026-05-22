#include "mem/memory.h"

#include "device/uart.h"

#include <stdexcept>

namespace mycpu {

Memory::Memory(std::uint64_t size_bytes, std::uint64_t ram_base)
        : ram_(static_cast<std::size_t>(size_bytes), 0),
            ram_base_(ram_base) {}

void Memory::AttachUart(Uart* uart) {
    uart_ = uart;
}

std::uint64_t Memory::size_bytes() const {
    return ram_.size();
}

std::uint64_t Memory::ram_base() const {
    return ram_base_;
}

bool Memory::IsUart(std::uint64_t paddr) const {
    return paddr == kUartData || paddr == kUartLsr;
}

bool Memory::InRam(std::uint64_t paddr, std::size_t width) const {
    if (paddr < ram_base_) {
        return false;
    }
    const std::uint64_t off = paddr - ram_base_;
    return off <= ram_.size() && width <= ram_.size() - static_cast<std::size_t>(off);
}

std::size_t Memory::ToRamOffset(std::uint64_t paddr) const {
    return static_cast<std::size_t>(paddr - ram_base_);
}

std::uint8_t Memory::Load8(std::uint64_t paddr) const {
    if (paddr == kUartData && uart_ != nullptr) {
        return uart_->ReadData();
    }
    if (paddr == kUartLsr && uart_ != nullptr) {
        return uart_->ReadLsr();
    }
    if (!InRam(paddr, 1)) {
        throw std::out_of_range("Load8 out of RAM range");
    }
    return ram_[ToRamOffset(paddr)];
}

std::uint16_t Memory::Load16(std::uint64_t paddr) const {
    if (!InRam(paddr, 2)) {
        throw std::out_of_range("Load16 out of RAM range");
    }
    const std::size_t off = ToRamOffset(paddr);
    const std::uint16_t lo = ram_[off];
    const std::uint16_t hi = static_cast<std::uint16_t>(ram_[off + 1] << 8);
    return static_cast<std::uint16_t>(lo | hi);
}

std::uint32_t Memory::Load32(std::uint64_t paddr) const {
    if (!InRam(paddr, 4)) {
        throw std::out_of_range("Load32 out of RAM range");
    }
    const std::size_t off = ToRamOffset(paddr);
    const std::uint32_t b0 = ram_[off];
    const std::uint32_t b1 = static_cast<std::uint32_t>(ram_[off + 1] << 8);
    const std::uint32_t b2 = static_cast<std::uint32_t>(ram_[off + 2] << 16);
    const std::uint32_t b3 = static_cast<std::uint32_t>(ram_[off + 3] << 24);
    return b0 | b1 | b2 | b3;
}

void Memory::Store8(std::uint64_t paddr, std::uint8_t value) {
    if (paddr == kUartData && uart_ != nullptr) {
        uart_->WriteData(value);
        return;
    }
    if (IsUart(paddr)) {
        return;
    }
    if (!InRam(paddr, 1)) {
        throw std::out_of_range("Store8 out of RAM range");
    }
    ram_[ToRamOffset(paddr)] = value;
}

void Memory::Store16(std::uint64_t paddr, std::uint16_t value) {
    if (!InRam(paddr, 2)) {
        throw std::out_of_range("Store16 out of RAM range");
    }
    const std::size_t off = ToRamOffset(paddr);
    ram_[off] = static_cast<std::uint8_t>(value & 0xFF);
    ram_[off + 1] = static_cast<std::uint8_t>((value >> 8) & 0xFF);
}

void Memory::Store32(std::uint64_t paddr, std::uint32_t value) {
    if (!InRam(paddr, 4)) {
        throw std::out_of_range("Store32 out of RAM range");
    }
    const std::size_t off = ToRamOffset(paddr);
    ram_[off] = static_cast<std::uint8_t>(value & 0xFF);
    ram_[off + 1] = static_cast<std::uint8_t>((value >> 8) & 0xFF);
    ram_[off + 2] = static_cast<std::uint8_t>((value >> 16) & 0xFF);
    ram_[off + 3] = static_cast<std::uint8_t>((value >> 24) & 0xFF);
}

void Memory::WriteBytes(std::uint64_t paddr, const std::uint8_t* data, std::size_t len) {
    if (!InRam(paddr, len)) {
        throw std::out_of_range("WriteBytes out of RAM range");
    }
    const std::size_t off = ToRamOffset(paddr);
    for (std::size_t i = 0; i < len; ++i) {
        ram_[off + i] = data[i];
    }
}

}  // namespace mycpu
