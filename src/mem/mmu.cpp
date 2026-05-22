#include "mem/mmu.h"

#include "mem/memory.h"

namespace mycpu {

void Mmu::AttachMemory(const Memory* memory) {
    memory_ = memory;
}

void Mmu::ConfigureDirectMap(std::uint64_t ram_base, std::uint64_t ram_size) {
    ram_base_ = ram_base;
    ram_size_ = ram_size;
}

void Mmu::SetPageTableBase(std::uint64_t pgdl) {
    pgdl_ = pgdl;
}

void Mmu::SetPrivilegeLevel(std::uint8_t plv) {
    plv_ = static_cast<std::uint8_t>(plv & 0x3U);
}

TranslateResult Mmu::Translate(std::uint64_t vaddr, bool is_store, bool is_fetch) const {
    TranslateResult out;
    const bool in_ram = (vaddr >= ram_base_) && (vaddr < (ram_base_ + ram_size_));
    const bool is_uart = (vaddr == Memory::kUartData) || (vaddr == Memory::kUartLsr);

    if (in_ram || is_uart) {
        out.ok = true;
        out.paddr = vaddr;
        out.ecode = 0;
        return out;
    }

    if (memory_ != nullptr && pgdl_ != 0) {
        const std::uint64_t vpn = vaddr >> 12;
        const std::uint64_t l1_index = (vpn >> 9) & 0x1FFULL;
        const std::uint64_t l2_index = vpn & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl_ + (l1_index * 8ULL);

        auto read_pte = [&](std::uint64_t paddr, std::uint64_t* pte) -> bool {
            try {
                const std::uint64_t lo = static_cast<std::uint64_t>(memory_->Load32(paddr));
                const std::uint64_t hi = static_cast<std::uint64_t>(memory_->Load32(paddr + 4));
                if (pte != nullptr) {
                    *pte = lo | (hi << 32);
                }
                return true;
            } catch (...) {
                return false;
            }
        };

        auto permission_ecode = [&](bool store, bool fetch) -> std::uint32_t {
            if (fetch) {
                return 3;  // PIF
            }
            if (store) {
                return 2;  // PIS
            }
            return 1;      // PIL
        };

        auto resolve_leaf = [&](std::uint64_t pte, TranslateResult* result) -> bool {
            const bool valid = (pte & 0x1ULL) != 0;
            const bool can_read = (pte & 0x2ULL) != 0;
            const bool can_write = (pte & 0x4ULL) != 0;
            const bool can_exec = (pte & 0x8ULL) != 0;
            const bool user_page = (pte & 0x10ULL) != 0;

            if (!valid) {
                if (result != nullptr) {
                    result->ok = false;
                    result->paddr = 0;
                    result->ecode = 0x3F;
                }
                return false;
            }

            // In user mode, accessing a kernel-only page should raise PPI first.
            if (plv_ != 0 && !user_page) {
                if (result != nullptr) {
                    result->ok = false;
                    result->paddr = 0;
                    result->ecode = 7;  // PPI
                }
                return false;
            }

            if ((is_fetch && !can_exec) ||
                (is_store && !can_write) ||
                (!is_fetch && !is_store && !can_read)) {
                if (result != nullptr) {
                    result->ok = false;
                    result->paddr = 0;
                    result->ecode = permission_ecode(is_store, is_fetch);
                }
                return false;
            }

            if (result != nullptr) {
                result->ok = true;
                result->paddr = (pte & ~0xFFFULL) | (vaddr & 0xFFFULL);
                result->ecode = 0;
            }
            return true;
        };

        std::uint64_t l1_pte = 0;
        if (!read_pte(l1_pte_addr, &l1_pte)) {
            out.ok = false;
            out.paddr = 0;
            out.ecode = 0x3F;
            return out;
        }

        const bool l1_valid = (l1_pte & 0x1ULL) != 0;
        const bool l1_leaf = (l1_pte & 0xEULL) != 0;

        if (!l1_valid) {
            out.ok = false;
            out.paddr = 0;
            out.ecode = 0x3F;
            return out;
        }

        if (l1_leaf) {
            resolve_leaf(l1_pte, &out);
            return out;
        }

        const std::uint64_t l2_base = l1_pte & ~0xFFFULL;
        const std::uint64_t l2_pte_addr = l2_base + (l2_index * 8ULL);
        std::uint64_t l2_pte = 0;
        if (!read_pte(l2_pte_addr, &l2_pte)) {
            out.ok = false;
            out.paddr = 0;
            out.ecode = 0x3F;
            return out;
        }

        resolve_leaf(l2_pte, &out);
        return out;
    }

    out.ok = false;
    out.paddr = 0;
    out.ecode = 0x3F;
    return out;
}

}  // namespace mycpu
