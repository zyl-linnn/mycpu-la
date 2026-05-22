#include "mem/tlb.h"

namespace mycpu {

bool Tlb::Probe(std::uint64_t vaddr, std::uint64_t* paddr) const {
    const std::uint64_t vpn = vaddr >> 12;
    const std::uint64_t offset = vaddr & 0xFFFULL;

    for (const Entry& e : entries_) {
        if (!e.valid || e.vpn != vpn) {
            continue;
        }
        if (paddr != nullptr) {
            *paddr = e.ppn | offset;
        }
        return true;
    }

    return false;
}

void Tlb::Insert(std::uint64_t vaddr, std::uint64_t paddr) {
    entries_[replace_idx_].vpn = vaddr >> 12;
    entries_[replace_idx_].ppn = paddr & ~0xFFFULL;
    entries_[replace_idx_].valid = true;
    replace_idx_ = (replace_idx_ + 1) % kEntryCount;
}

void Tlb::Clear() {
    for (Entry& e : entries_) {
        e.valid = false;
        e.vpn = 0;
        e.ppn = 0;
    }
    replace_idx_ = 0;
}

}  // namespace mycpu
