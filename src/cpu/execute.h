#pragma once

#include "cpu/decode.h"
#include "cpu/csr.h"
#include "mem/memory.h"

#include <array>
#include <cstdint>

namespace mycpu {

void ExecuteDecoded(const DecodedInst& decoded,
                   std::uint64_t inst_pc,
                   std::array<std::uint64_t, 32>& regs,
                   Memory& memory,
                   CsrFile& csr,
                   std::uint64_t* pc,
                   bool* halted);

}  // namespace mycpu
