#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mycpu {

class Tlb {
public:
    bool Probe(std::uint64_t vaddr, std::uint64_t* paddr) const;
    void Insert(std::uint64_t vaddr, std::uint64_t paddr);
    void Clear();

private:
    static constexpr std::size_t kEntryCount = 8;

    struct Entry {
        std::uint64_t vpn = 0;
        std::uint64_t ppn = 0;
        bool valid = false;
    };

    std::array<Entry, kEntryCount> entries_{};
    std::size_t replace_idx_ = 0;
};

}  // namespace mycpu
