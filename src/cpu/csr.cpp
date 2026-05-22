#include "cpu/csr.h"

namespace mycpu {

std::uint64_t CsrFile::Read(std::uint16_t addr) const {
    return regs_[addr];
}

void CsrFile::Write(std::uint16_t addr, std::uint64_t value) {
    regs_[addr] = value;
}

}  // namespace mycpu
