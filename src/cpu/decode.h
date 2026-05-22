#pragma once

#include <cstdint>
#include <string>

namespace mycpu {

enum class InstKind {
    Illegal,
    Nop,
    Break,
    Syscall,
    Ertn,
    AddW,
    SubW,
    Slt,
    Sltu,
    Slti,
    Sltui,
    AddiW,
    Nor,
    And,
    Or,
    Xor,
    SllW,
    SrlW,
    SraW,
    SlliW,
    SrliW,
    SraiW,
    Andi,
    Ori,
    Xori,
    Beqz,
    Bnez,
    Beq,
    Bne,
    B,
    Bl,
    Jirl,
    LdB,
    LdH,
    LdW,
    StB,
    StH,
    StW,
    LdBU,
    LdHU,
    Csrrd,
    Csrwr,
    Csrxchg,
};

struct DecodedInst {
    InstKind kind = InstKind::Illegal;
    std::string mnemonic = "unknown";
    std::uint8_t rd = 0;
    std::uint8_t rj = 0;
    std::uint8_t rk = 0;
    std::int32_t imm = 0;
    std::uint32_t uimm = 0;
    std::uint16_t csr_num = 0;
    bool uses_imm = false;
    bool uses_csr = false;
    bool is_break = false;
    bool is_nop = false;
    bool illegal = true;
};

DecodedInst DecodeInstruction(std::uint32_t inst);
std::string FormatInstruction(std::uint32_t inst, const DecodedInst& decoded);

}  // namespace mycpu
