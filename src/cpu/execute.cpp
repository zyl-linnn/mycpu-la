#include "cpu/execute.h"

namespace mycpu {

namespace {

std::uint64_t SignExt32(std::uint32_t value) {
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(value)));
}

std::uint64_t AddSignedOffset(std::uint64_t base, std::int32_t off) {
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(base) + static_cast<std::int64_t>(off));
}

}  // namespace

void ExecuteDecoded(const DecodedInst& decoded,
                   std::uint64_t inst_pc,
                   std::array<std::uint64_t, 32>& regs,
                   Memory& memory,
                   CsrFile& csr,
                   std::uint64_t* pc,
                   bool* halted) {
    if (decoded.is_break || decoded.kind == InstKind::Break) {
        if (halted != nullptr) {
            *halted = true;
        }
        return;
    }

    if (decoded.illegal) {
        if (halted != nullptr) {
            *halted = true;
        }
        return;
    }

    std::uint64_t next_pc = inst_pc + 4;

    switch (decoded.kind) {
    case InstKind::Nop:
        break;
    case InstKind::AddW: {
        const std::uint32_t tmp = static_cast<std::uint32_t>(regs[decoded.rj]) +
                                  static_cast<std::uint32_t>(regs[decoded.rk]);
        regs[decoded.rd] = SignExt32(tmp);
        break;
    }
    case InstKind::SubW: {
        const std::uint32_t tmp = static_cast<std::uint32_t>(regs[decoded.rj]) -
                                  static_cast<std::uint32_t>(regs[decoded.rk]);
        regs[decoded.rd] = SignExt32(tmp);
        break;
    }
    case InstKind::AddiW: {
        const std::uint32_t tmp = static_cast<std::uint32_t>(regs[decoded.rj]) +
                                  static_cast<std::uint32_t>(decoded.imm);
        regs[decoded.rd] = SignExt32(tmp);
        break;
    }
    case InstKind::Slt:
        regs[decoded.rd] = static_cast<std::int64_t>(regs[decoded.rj]) < static_cast<std::int64_t>(regs[decoded.rk]) ? 1 : 0;
        break;
    case InstKind::Sltu:
        regs[decoded.rd] = regs[decoded.rj] < regs[decoded.rk] ? 1 : 0;
        break;
    case InstKind::Slti:
        regs[decoded.rd] = static_cast<std::int64_t>(regs[decoded.rj]) < static_cast<std::int64_t>(decoded.imm) ? 1 : 0;
        break;
    case InstKind::Sltui:
        regs[decoded.rd] = regs[decoded.rj] < static_cast<std::uint64_t>(static_cast<std::int64_t>(decoded.imm)) ? 1 : 0;
        break;
    case InstKind::Nor:
        regs[decoded.rd] = ~(regs[decoded.rj] | regs[decoded.rk]);
        break;
    case InstKind::And:
        regs[decoded.rd] = regs[decoded.rj] & regs[decoded.rk];
        break;
    case InstKind::Or:
        regs[decoded.rd] = regs[decoded.rj] | regs[decoded.rk];
        break;
    case InstKind::Xor:
        regs[decoded.rd] = regs[decoded.rj] ^ regs[decoded.rk];
        break;
    case InstKind::SllW: {
        const std::uint32_t sh = static_cast<std::uint32_t>(regs[decoded.rk] & 0x1F);
        const std::uint32_t tmp = static_cast<std::uint32_t>(regs[decoded.rj]) << sh;
        regs[decoded.rd] = SignExt32(tmp);
        break;
    }
    case InstKind::SrlW: {
        const std::uint32_t sh = static_cast<std::uint32_t>(regs[decoded.rk] & 0x1F);
        const std::uint32_t tmp = static_cast<std::uint32_t>(regs[decoded.rj]) >> sh;
        regs[decoded.rd] = SignExt32(tmp);
        break;
    }
    case InstKind::SraW: {
        const std::uint32_t sh = static_cast<std::uint32_t>(regs[decoded.rk] & 0x1F);
        const auto v = static_cast<std::int32_t>(static_cast<std::uint32_t>(regs[decoded.rj]));
        regs[decoded.rd] = static_cast<std::uint64_t>(static_cast<std::int64_t>(v >> sh));
        break;
    }
    case InstKind::SlliW: {
        const std::uint32_t tmp = static_cast<std::uint32_t>(regs[decoded.rj]) << (decoded.uimm & 0x1F);
        regs[decoded.rd] = SignExt32(tmp);
        break;
    }
    case InstKind::SrliW: {
        const std::uint32_t tmp = static_cast<std::uint32_t>(regs[decoded.rj]) >> (decoded.uimm & 0x1F);
        regs[decoded.rd] = SignExt32(tmp);
        break;
    }
    case InstKind::SraiW: {
        const auto v = static_cast<std::int32_t>(static_cast<std::uint32_t>(regs[decoded.rj]));
        regs[decoded.rd] = static_cast<std::uint64_t>(static_cast<std::int64_t>(v >> (decoded.uimm & 0x1F)));
        break;
    }
    case InstKind::Andi:
        regs[decoded.rd] = regs[decoded.rj] & decoded.uimm;
        break;
    case InstKind::Ori:
        regs[decoded.rd] = regs[decoded.rj] | decoded.uimm;
        break;
    case InstKind::Xori:
        regs[decoded.rd] = regs[decoded.rj] ^ decoded.uimm;
        break;
    case InstKind::LdB: {
        const std::uint64_t addr = AddSignedOffset(regs[decoded.rj], decoded.imm);
        regs[decoded.rd] = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int8_t>(memory.Load8(addr))));
        break;
    }
    case InstKind::LdH: {
        const std::uint64_t addr = AddSignedOffset(regs[decoded.rj], decoded.imm);
        regs[decoded.rd] = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(memory.Load16(addr))));
        break;
    }
    case InstKind::LdW: {
        const std::uint64_t addr = AddSignedOffset(regs[decoded.rj], decoded.imm);
        const std::uint32_t value = memory.Load32(addr);
        regs[decoded.rd] = SignExt32(value);
        break;
    }
    case InstKind::LdBU: {
        const std::uint64_t addr = AddSignedOffset(regs[decoded.rj], decoded.imm);
        regs[decoded.rd] = memory.Load8(addr);
        break;
    }
    case InstKind::LdHU: {
        const std::uint64_t addr = AddSignedOffset(regs[decoded.rj], decoded.imm);
        regs[decoded.rd] = memory.Load16(addr);
        break;
    }
    case InstKind::StB: {
        const std::uint64_t addr = AddSignedOffset(regs[decoded.rj], decoded.imm);
        memory.Store8(addr, static_cast<std::uint8_t>(regs[decoded.rd]));
        break;
    }
    case InstKind::StH: {
        const std::uint64_t addr = AddSignedOffset(regs[decoded.rj], decoded.imm);
        memory.Store16(addr, static_cast<std::uint16_t>(regs[decoded.rd]));
        break;
    }
    case InstKind::StW: {
        const std::uint64_t addr = AddSignedOffset(regs[decoded.rj], decoded.imm);
        memory.Store32(addr, static_cast<std::uint32_t>(regs[decoded.rd]));
        break;
    }
    case InstKind::Beqz:
        if (regs[decoded.rj] == 0) {
            next_pc = inst_pc + static_cast<std::int64_t>(decoded.imm);
        }
        break;
    case InstKind::Bnez:
        if (regs[decoded.rj] != 0) {
            next_pc = inst_pc + static_cast<std::int64_t>(decoded.imm);
        }
        break;
    case InstKind::Beq:
        if (regs[decoded.rj] == regs[decoded.rd]) {
            next_pc = inst_pc + static_cast<std::int64_t>(decoded.imm);
        }
        break;
    case InstKind::Bne:
        if (regs[decoded.rj] != regs[decoded.rd]) {
            next_pc = inst_pc + static_cast<std::int64_t>(decoded.imm);
        }
        break;
    case InstKind::B:
        next_pc = inst_pc + static_cast<std::int64_t>(decoded.imm);
        break;
    case InstKind::Bl:
        regs[1] = inst_pc + 4;
        next_pc = inst_pc + static_cast<std::int64_t>(decoded.imm);
        break;
    case InstKind::Jirl: {
        const std::uint64_t ret = inst_pc + 4;
        next_pc = AddSignedOffset(regs[decoded.rj], decoded.imm);
        regs[decoded.rd] = ret;
        break;
    }
    case InstKind::Csrrd:
        regs[decoded.rd] = csr.Read(decoded.csr_num);
        break;
    case InstKind::Csrwr: {
        const std::uint64_t old = csr.Read(decoded.csr_num);
        csr.Write(decoded.csr_num, regs[decoded.rd]);
        regs[decoded.rd] = old;
        break;
    }
    case InstKind::Csrxchg: {
        const std::uint64_t old = csr.Read(decoded.csr_num);
        const std::uint64_t mask = regs[decoded.rj];
        const std::uint64_t writev = regs[decoded.rd];
        const std::uint64_t merged = (old & ~mask) | (writev & mask);
        csr.Write(decoded.csr_num, merged);
        regs[decoded.rd] = old;
        break;
    }
    case InstKind::Ertn:
        next_pc = csr.Read(0x6);
        break;
    case InstKind::Syscall:
        if (halted != nullptr) {
            *halted = true;
        }
        break;
    default:
        break;
    }

    // Keep architectural invariant: r0 is always zero.
    regs[0] = 0;

    if (pc != nullptr) {
        *pc = next_pc;
    }
}

}  // namespace mycpu
