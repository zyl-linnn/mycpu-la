#pragma once

#include <cstdint>

namespace mycpu {

class Memory;

struct TranslateResult {
    bool ok = true;
    std::uint64_t paddr = 0;
    std::uint32_t ecode = 0;
};

class Mmu {
public:
    void AttachMemory(const Memory* memory);
    void ConfigureDirectMap(std::uint64_t ram_base, std::uint64_t ram_size);
    void SetPageTableBase(std::uint64_t pgdl);
    void SetPrivilegeLevel(std::uint8_t plv);
    TranslateResult Translate(std::uint64_t vaddr, bool is_store, bool is_fetch) const;

private:
    const Memory* memory_ = nullptr;
    std::uint64_t ram_base_ = 0;
    std::uint64_t ram_size_ = 0;
    std::uint64_t pgdl_ = 0;
    std::uint8_t plv_ = 0;
};

}  // namespace mycpu
