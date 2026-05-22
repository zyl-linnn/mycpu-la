#include "cpu/decode.h"

#include "util/bitops.h"

#include <iomanip>
#include <sstream>

namespace mycpu {

namespace {

std::uint8_t Rd(std::uint32_t inst) {
    return static_cast<std::uint8_t>(inst & 0x1F);
}

std::uint8_t Rj(std::uint32_t inst) {
    return static_cast<std::uint8_t>((inst >> 5) & 0x1F);
}

std::uint8_t Rk(std::uint32_t inst) {
    return static_cast<std::uint8_t>((inst >> 10) & 0x1F);
}

std::int32_t Imm12S(std::uint32_t inst) {
    const auto imm = static_cast<std::uint64_t>((inst >> 10) & 0xFFF);
    return static_cast<std::int32_t>(SignExtend(imm, 12));
}

std::uint32_t Imm12U(std::uint32_t inst) {
    return (inst >> 10) & 0xFFF;
}

std::int32_t Offs16S2(std::uint32_t inst) {
    const auto imm16 = static_cast<std::uint64_t>((inst >> 10) & 0xFFFF);
    return static_cast<std::int32_t>(SignExtend(imm16, 16) << 2);
}

std::int32_t Offs26S2(std::uint32_t inst) {
    const auto imm26 = static_cast<std::uint64_t>(inst & 0x03FFFFFFU);
    return static_cast<std::int32_t>(SignExtend(imm26, 26) << 2);
}

std::int32_t Offs21S2(std::uint32_t inst) {
    const auto lo5 = static_cast<std::uint64_t>(inst & 0x1F);
    const auto hi16 = static_cast<std::uint64_t>((inst >> 10) & 0xFFFF);
    const auto imm21 = (hi16 << 5) | lo5;
    return static_cast<std::int32_t>(SignExtend(imm21, 21) << 2);
}

DecodedInst MakeRrr(InstKind kind, const char* name, std::uint32_t inst) {
    DecodedInst out;
    out.kind = kind;
    out.mnemonic = name;
    out.rd = Rd(inst);
    out.rj = Rj(inst);
    out.rk = Rk(inst);
    out.illegal = false;
    return out;
}

}  // namespace

DecodedInst DecodeInstruction(std::uint32_t inst) {
    DecodedInst out;

    if (inst == 0x03400000) {
        out.kind = InstKind::Nop;
        out.mnemonic = "nop";
        out.is_nop = true;
        out.illegal = false;
        return out;
    }

    if (inst == 0x002A0000) {
        out.kind = InstKind::Break;
        out.mnemonic = "break";
        out.is_break = true;
        out.illegal = false;
        return out;
    }

    if (inst == 0x06483800) {
        out.kind = InstKind::Ertn;
        out.mnemonic = "ertn";
        out.illegal = false;
        return out;
    }

    const std::uint32_t op17 = inst >> 15;
    const std::uint32_t op10 = inst >> 22;
    const std::uint32_t op6 = inst >> 26;

    if (op17 == 0x20) return MakeRrr(InstKind::AddW, "add.w", inst);
    if (op17 == 0x22) return MakeRrr(InstKind::SubW, "sub.w", inst);
    if (op17 == 0x24) return MakeRrr(InstKind::Slt, "slt", inst);
    if (op17 == 0x25) return MakeRrr(InstKind::Sltu, "sltu", inst);
    if (op17 == 0x28) return MakeRrr(InstKind::Nor, "nor", inst);
    if (op17 == 0x29) return MakeRrr(InstKind::And, "and", inst);
    if (op17 == 0x2A) return MakeRrr(InstKind::Or, "or", inst);
    if (op17 == 0x2B) return MakeRrr(InstKind::Xor, "xor", inst);
    if (op17 == 0x2E) return MakeRrr(InstKind::SllW, "sll.w", inst);
    if (op17 == 0x2F) return MakeRrr(InstKind::SrlW, "srl.w", inst);
    if (op17 == 0x30) return MakeRrr(InstKind::SraW, "sra.w", inst);

    if (op17 == 0x81) {
        out.kind = InstKind::SlliW;
        out.mnemonic = "slli.w";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.uimm = static_cast<std::uint32_t>(Rk(inst));
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op17 == 0x89) {
        out.kind = InstKind::SrliW;
        out.mnemonic = "srli.w";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.uimm = static_cast<std::uint32_t>(Rk(inst));
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op17 == 0x91) {
        out.kind = InstKind::SraiW;
        out.mnemonic = "srai.w";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.uimm = static_cast<std::uint32_t>(Rk(inst));
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op17 == 0x56) {
        out.kind = InstKind::Syscall;
        out.mnemonic = "syscall";
        out.illegal = false;
        return out;
    }

    if (op10 == 0x0A) {
        out.kind = InstKind::AddiW;
        out.mnemonic = "addi.w";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0x08) {
        out.kind = InstKind::Slti;
        out.mnemonic = "slti";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0x09) {
        out.kind = InstKind::Sltui;
        out.mnemonic = "sltui";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0x0D) {
        out.kind = InstKind::Andi;
        out.mnemonic = "andi";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.uimm = Imm12U(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0x0E) {
        out.kind = InstKind::Ori;
        out.mnemonic = "ori";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.uimm = Imm12U(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0x0F) {
        out.kind = InstKind::Xori;
        out.mnemonic = "xori";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.uimm = Imm12U(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0xA2) {
        out.kind = InstKind::LdW;
        out.mnemonic = "ld.w";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0xA0) {
        out.kind = InstKind::LdB;
        out.mnemonic = "ld.b";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0xA1) {
        out.kind = InstKind::LdH;
        out.mnemonic = "ld.h";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0xA4) {
        out.kind = InstKind::StB;
        out.mnemonic = "st.b";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0xA5) {
        out.kind = InstKind::StH;
        out.mnemonic = "st.h";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0xA8) {
        out.kind = InstKind::LdBU;
        out.mnemonic = "ld.bu";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0xA9) {
        out.kind = InstKind::LdHU;
        out.mnemonic = "ld.hu";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op10 == 0xA6) {
        out.kind = InstKind::StW;
        out.mnemonic = "st.w";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Imm12S(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op6 == 0x16) {
        out.kind = InstKind::Beq;
        out.mnemonic = "beq";
        out.rj = Rj(inst);
        out.rd = Rd(inst);
        out.imm = Offs16S2(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op6 == 0x10) {
        out.kind = InstKind::Beqz;
        out.mnemonic = "beqz";
        out.rj = Rj(inst);
        out.imm = Offs21S2(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op6 == 0x11) {
        out.kind = InstKind::Bnez;
        out.mnemonic = "bnez";
        out.rj = Rj(inst);
        out.imm = Offs21S2(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op6 == 0x17) {
        out.kind = InstKind::Bne;
        out.mnemonic = "bne";
        out.rj = Rj(inst);
        out.rd = Rd(inst);
        out.imm = Offs16S2(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op6 == 0x14) {
        out.kind = InstKind::B;
        out.mnemonic = "b";
        out.imm = Offs26S2(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op6 == 0x15) {
        out.kind = InstKind::Bl;
        out.mnemonic = "bl";
        out.imm = Offs26S2(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if (op6 == 0x13) {
        out.kind = InstKind::Jirl;
        out.mnemonic = "jirl";
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.imm = Offs16S2(inst);
        out.uses_imm = true;
        out.illegal = false;
        return out;
    }

    if ((inst >> 24) == 0x04) {
        out.csr_num = static_cast<std::uint16_t>((inst >> 10) & 0x3FFF);
        out.rd = Rd(inst);
        out.rj = Rj(inst);
        out.uses_csr = true;
        out.illegal = false;
        if (out.rj == 0) {
            out.kind = InstKind::Csrrd;
            out.mnemonic = "csrrd";
        } else if (out.rj == 1) {
            out.kind = InstKind::Csrwr;
            out.mnemonic = "csrwr";
        } else {
            out.kind = InstKind::Csrxchg;
            out.mnemonic = "csrxchg";
        }
        return out;
    }

    out.kind = InstKind::Illegal;
    out.mnemonic = "illegal";
    out.illegal = true;
    return out;
}

std::string FormatInstruction(std::uint32_t inst, const DecodedInst& decoded) {
    std::ostringstream oss;
    oss << decoded.mnemonic;

    switch (decoded.kind) {
    case InstKind::AddW:
    case InstKind::SubW:
    case InstKind::Slt:
    case InstKind::Sltu:
    case InstKind::Nor:
    case InstKind::And:
    case InstKind::Or:
    case InstKind::Xor:
    case InstKind::SllW:
    case InstKind::SrlW:
    case InstKind::SraW:
        oss << " r" << static_cast<int>(decoded.rd)
            << ", r" << static_cast<int>(decoded.rj)
            << ", r" << static_cast<int>(decoded.rk);
        break;
    case InstKind::AddiW:
    case InstKind::Slti:
    case InstKind::Sltui:
    case InstKind::LdB:
    case InstKind::LdH:
    case InstKind::LdW:
    case InstKind::StB:
    case InstKind::StH:
    case InstKind::StW:
    case InstKind::LdBU:
    case InstKind::LdHU:
        oss << " r" << static_cast<int>(decoded.rd)
            << ", r" << static_cast<int>(decoded.rj)
            << ", " << decoded.imm;
        break;
    case InstKind::SlliW:
    case InstKind::SrliW:
    case InstKind::SraiW:
        oss << " r" << static_cast<int>(decoded.rd)
            << ", r" << static_cast<int>(decoded.rj)
            << ", " << decoded.uimm;
        break;
    case InstKind::Andi:
    case InstKind::Ori:
    case InstKind::Xori:
        oss << " r" << static_cast<int>(decoded.rd)
            << ", r" << static_cast<int>(decoded.rj)
            << ", 0x" << std::hex << decoded.uimm << std::dec;
        break;
    case InstKind::Beq:
    case InstKind::Bne:
        oss << " r" << static_cast<int>(decoded.rj)
            << ", r" << static_cast<int>(decoded.rd)
            << ", " << decoded.imm;
        break;
    case InstKind::Beqz:
    case InstKind::Bnez:
        oss << " r" << static_cast<int>(decoded.rj)
            << ", " << decoded.imm;
        break;
    case InstKind::B:
    case InstKind::Bl:
        oss << " " << decoded.imm;
        break;
    case InstKind::Jirl:
        oss << " r" << static_cast<int>(decoded.rd)
            << ", r" << static_cast<int>(decoded.rj)
            << ", " << decoded.imm;
        break;
    case InstKind::Csrrd:
        oss << " r" << static_cast<int>(decoded.rd)
            << ", 0x" << std::hex << decoded.csr_num << std::dec;
        break;
    case InstKind::Csrwr:
        oss << " r" << static_cast<int>(decoded.rd)
            << ", 0x" << std::hex << decoded.csr_num << std::dec;
        break;
    case InstKind::Csrxchg:
        oss << " r" << static_cast<int>(decoded.rd)
            << ", r" << static_cast<int>(decoded.rj)
            << ", 0x" << std::hex << decoded.csr_num << std::dec;
        break;
    default:
        break;
    }

    oss << " ; raw=0x" << std::hex << std::setw(8) << std::setfill('0') << inst << std::dec;
    return oss.str();
}

}  // namespace mycpu
