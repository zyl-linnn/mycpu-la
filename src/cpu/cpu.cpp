#include "cpu/cpu.h"

#include "cpu/decode.h"
#include "cpu/execute.h"
#include "util/log.h"

#include <exception>
#include <stdexcept>
#include <utility>

namespace mycpu {

namespace {

bool IsLoadKind(InstKind kind) {
    return kind == InstKind::LdB || kind == InstKind::LdH || kind == InstKind::LdW ||
           kind == InstKind::LdBU || kind == InstKind::LdHU;
}

bool IsStoreKind(InstKind kind) {
    return kind == InstKind::StB || kind == InstKind::StH || kind == InstKind::StW;
}

bool IsConditionalBranchKind(InstKind kind) {
    return kind == InstKind::Beqz || kind == InstKind::Bnez ||
           kind == InstKind::Beq || kind == InstKind::Bne;
}

bool WritesRegKind(InstKind kind) {
    switch (kind) {
    case InstKind::AddW:
    case InstKind::SubW:
    case InstKind::Slt:
    case InstKind::Sltu:
    case InstKind::Slti:
    case InstKind::Sltui:
    case InstKind::AddiW:
    case InstKind::Nor:
    case InstKind::And:
    case InstKind::Or:
    case InstKind::Xor:
    case InstKind::SllW:
    case InstKind::SrlW:
    case InstKind::SraW:
    case InstKind::SlliW:
    case InstKind::SrliW:
    case InstKind::SraiW:
    case InstKind::Andi:
    case InstKind::Ori:
    case InstKind::Xori:
    case InstKind::LdB:
    case InstKind::LdH:
    case InstKind::LdW:
    case InstKind::LdBU:
    case InstKind::LdHU:
    case InstKind::Bl:
    case InstKind::Jirl:
    case InstKind::Csrrd:
    case InstKind::Csrwr:
    case InstKind::Csrxchg:
        return true;
    default:
        return false;
    }
}

std::uint8_t DestRegForKind(const DecodedInst& decoded) {
    if (decoded.kind == InstKind::Bl) {
        return 1;
    }
    return decoded.rd;
}

std::uint8_t MemWidthForKind(InstKind kind) {
    switch (kind) {
    case InstKind::LdB:
    case InstKind::LdBU:
    case InstKind::StB:
        return 1;
    case InstKind::LdH:
    case InstKind::LdHU:
    case InstKind::StH:
        return 2;
    case InstKind::LdW:
    case InstKind::StW:
        return 4;
    default:
        return 0;
    }
}

bool IsUnsignedLoad(InstKind kind) {
    return kind == InstKind::LdBU || kind == InstKind::LdHU;
}

constexpr std::uint16_t kCsrCrmd = 0x0;
constexpr std::uint16_t kCsrPrmd = 0x1;
constexpr std::uint16_t kCsrEcfg = 0x4;
constexpr std::uint16_t kCsrEstat = 0x5;
constexpr std::uint16_t kCsrEra = 0x6;
constexpr std::uint16_t kCsrBadv = 0x7;
constexpr std::uint16_t kCsrBadi = 0x8;
constexpr std::uint16_t kCsrEentry = 0xC;
constexpr std::uint16_t kCsrPgdl = 0x19;
constexpr std::uint16_t kCsrTcfg = 0x41;
constexpr std::uint16_t kCsrTval = 0x42;
constexpr std::uint16_t kCsrTiclr = 0x44;

constexpr std::uint64_t kCrmdIeBit = 1ULL << 2;
constexpr std::uint64_t kEcfgLIE11Bit = 1ULL << 11;
constexpr std::uint64_t kEstatIs11Bit = 1ULL << 11;
constexpr std::uint64_t kLowModeBitsMask = 0x7ULL;

constexpr std::array<std::uint16_t, 8> kDiffCsrAddrs = {
    kCsrCrmd,
    kCsrPrmd,
    kCsrEcfg,
    kCsrEstat,
    kCsrEra,
    kCsrEentry,
    kCsrPgdl,
    kCsrTcfg,
};

bool IsMisalignedAccess(std::uint64_t vaddr, std::uint8_t width) {
    return (width == 2 && (vaddr & 0x1ULL) != 0) ||
           (width == 4 && (vaddr & 0x3ULL) != 0);
}

std::uint64_t SignExt32(std::uint32_t value) {
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(value)));
}

std::uint64_t AddSignedOffset(std::uint64_t base, std::int32_t off) {
    return static_cast<std::uint64_t>(static_cast<std::int64_t>(base) + static_cast<std::int64_t>(off));
}

ExceptionCode ExceptionFromMmuEcode(std::uint32_t ecode) {
    switch (ecode) {
    case 1:
        return ExceptionCode::PIL;
    case 2:
        return ExceptionCode::PIS;
    case 3:
        return ExceptionCode::PIF;
    case 7:
        return ExceptionCode::PPI;
    case 0x3F:
    default:
        return ExceptionCode::Tlbr;
    }
}

std::array<std::uint64_t, 8> SnapshotDiffCsrs(const CsrFile& csr) {
    std::array<std::uint64_t, 8> out{};
    for (std::size_t i = 0; i < out.size(); ++i) {
        out[i] = csr.Read(kDiffCsrAddrs[i]);
    }
    return out;
}

}  // namespace

Cpu::Cpu(std::uint64_t mem_size_bytes)
    : memory_(mem_size_bytes) {
    memory_.AttachUart(&uart_);
    mmu_.AttachMemory(&memory_);
    mmu_.ConfigureDirectMap(memory_.ram_base(), memory_.size_bytes());
    entry_pc_ = memory_.ram_base();
    memory_.Store32(entry_pc_, 0x002A0000);
}

void Cpu::Configure(bool trace_enabled, bool stats_enabled) {
    trace_.set_enabled(trace_enabled);
    print_stats_ = stats_enabled;
}

bool Cpu::EnableDiffTestDump(const std::string& path, std::string* error) {
    return difftest_.ConfigureDump(path, error);
}

bool Cpu::EnableDiffTestCompare(const std::string& path, std::string* error) {
    return difftest_.ConfigureCompare(path, error);
}

bool Cpu::FinalizeDiffTest(std::string* error) const {
    return difftest_.Finalize(error);
}

bool Cpu::StartGdbStub(int port, std::string* error) {
    GdbStub::Hooks hooks{};
    hooks.read_reg = [this](std::size_t idx) { return this->ReadReg(idx); };
    hooks.write_reg = [this](std::size_t idx, std::uint64_t value) { this->WriteReg(idx, value); };
    hooks.read_pc = [this]() { return this->ReadPc(); };
    hooks.write_pc = [this](std::uint64_t value) { this->WritePc(value); };
    hooks.read_mem8 = [this](std::uint64_t paddr) { return this->ReadMem8(paddr); };
    hooks.write_mem8 = [this](std::uint64_t paddr, std::uint8_t value) { this->WriteMem8(paddr, value); };

    if (!gdb_stub_.Start(port, hooks)) {
        if (error != nullptr) {
            *error = gdb_stub_.status();
        }
        return false;
    }
    if (error != nullptr) {
        error->clear();
    }
    return true;
}

void Cpu::StopGdbStub() {
    gdb_stub_.Stop();
}

std::string Cpu::GdbStatus() const {
    return gdb_stub_.status();
}

bool Cpu::LoadElf(const std::string& path, std::string* error) {
    if (!loader_.Load64(path, memory_, &entry_pc_, error)) {
        return false;
    }
    pc_ = entry_pc_;
    return true;
}

void Cpu::LoadRawProgram(const std::vector<std::uint32_t>& words, std::uint64_t start_pc) {
    for (std::size_t i = 0; i < words.size(); ++i) {
        memory_.Store32(start_pc + static_cast<std::uint64_t>(i * 4ULL), words[i]);
    }
    entry_pc_ = start_pc;
    pc_ = entry_pc_;
}

void Cpu::Reset() {
    regs_.fill(0);
    if_id_ = {};
    id_ex_ = {};
    ex_mem_ = {};
    mem_wb_ = {};
    exception_ = {};
    halted_ = false;
    pc_ = entry_pc_;
    timer_.Configure(0, false);
    tlb_.Clear();
    mmu_.SetPageTableBase(0);
    mmu_.SetPrivilegeLevel(0);
    csr_.Write(kCsrEentry, entry_pc_);
    csr_.Write(kCsrPgdl, 0);
    csr_.Write(kCsrCrmd, 0);
    csr_.Write(kCsrPrmd, 0);
}

void Cpu::Run(bool pipeline_mode, std::uint64_t max_cycles) {
    for (std::uint64_t i = 0; i < max_cycles && !halted_; ++i) {
        if (pipeline_mode) {
            StepOneCyclePipeline();
        } else {
            StepOneCycleSingle();
        }
    }

    if (print_stats_) {
        PrintStats();
    }
}

void Cpu::PrintStats() const {
    LogInfo(stats_.BuildReport());
}

std::uint64_t Cpu::ReadReg(std::size_t idx) const {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    return regs_[idx];
}

void Cpu::WriteReg(std::size_t idx, std::uint64_t value) {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    regs_[idx] = value;
    regs_[0] = 0;
}

std::uint8_t Cpu::ReadMem8(std::uint64_t paddr) const {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    return memory_.Load8(paddr);
}

void Cpu::WriteMem8(std::uint64_t paddr, std::uint8_t value) {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    memory_.Store8(paddr, value);
}

std::uint32_t Cpu::ReadMem32(std::uint64_t paddr) const {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    return memory_.Load32(paddr);
}

void Cpu::WriteMem32(std::uint64_t paddr, std::uint32_t value) {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    memory_.Store32(paddr, value);
}

std::uint64_t Cpu::ReadCsr(std::uint16_t addr) const {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    return csr_.Read(addr);
}

void Cpu::WriteCsr(std::uint16_t addr, std::uint64_t value) {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    csr_.Write(addr, value);
    if (addr == kCsrCrmd) {
        mmu_.SetPrivilegeLevel(static_cast<std::uint8_t>(value & 0x3ULL));
    } else if (addr == kCsrPgdl) {
        mmu_.SetPageTableBase(value);
    } else if (addr == kCsrTcfg) {
        const bool en = (value & 0x1ULL) != 0;
        const bool periodic = (value & 0x2ULL) != 0;
        const std::uint64_t init = value >> 2;
        timer_.Configure(en ? (init == 0 ? 1 : init) : 0, periodic);
        csr_.Write(kCsrTval, timer_.value());
    } else if (addr == kCsrTiclr) {
        timer_.ClearInterrupt();
        csr_.Write(kCsrEstat, csr_.Read(kCsrEstat) & ~kEstatIs11Bit);
    }
}

std::uint64_t Cpu::ReadPc() const {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    return pc_;
}

void Cpu::WritePc(std::uint64_t value) {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    pc_ = value;
}

std::uint64_t Cpu::ram_base() const {
    return memory_.ram_base();
}

std::uint32_t Cpu::FetchInst(std::uint64_t pc) {
    if ((pc & 0x3ULL) != 0) {
        if (!exception_.pending) {
            RaiseTrap(ExceptionCode::ADEF, pc, pc, 0);
        }
        return 0x03400000;
    }

    stats_.IncIcacheAccess();
    if (icache_.Access(pc)) {
        stats_.IncIcacheHit();
    }

    std::uint64_t paddr = 0;
    if (!tlb_.Probe(pc, &paddr)) {
        const TranslateResult tr = mmu_.Translate(pc, false, true);
        if (!tr.ok) {
            if (!exception_.pending) {
                RaiseTrap(ExceptionFromMmuEcode(tr.ecode), pc, pc, 0);
            }
            return 0x03400000;
        }
        paddr = tr.paddr;
        tlb_.Insert(pc, paddr);
    }

    try {
        return memory_.Load32(paddr);
    } catch (const std::exception&) {
        if (!exception_.pending) {
            RaiseTrap(ExceptionCode::ADEM, pc, paddr, 0);
        }
        return 0x03400000;
    }
}

void Cpu::ExecuteOne(std::uint64_t inst_pc, std::uint32_t inst) {
    const DecodedInst decoded = DecodeInstruction(inst);

    const auto check_step = [&]() {
        regs_[0] = 0;
        if (!difftest_.CheckStep(inst_pc, regs_, SnapshotDiffCsrs(csr_))) {
            halted_ = true;
            LogError(std::string("difftest mismatch: ") + difftest_.last_error());
        }
    };

    trace_.Emit(TraceEvent{
        inst_pc,
        inst,
        FormatInstruction(inst, decoded),
    });

    if (decoded.kind == InstKind::Syscall) {
        RaiseTrap(ExceptionCode::Syscall, inst_pc, 0, inst);
        stats_.IncInstructions();
        check_step();
        return;
    }
    if (decoded.kind == InstKind::Illegal) {
        RaiseTrap(ExceptionCode::Invalid, inst_pc, 0, inst);
        stats_.IncInstructions();
        check_step();
        return;
    }

    if (IsLoadKind(decoded.kind) || IsStoreKind(decoded.kind)) {
        const std::uint64_t vaddr = AddSignedOffset(regs_[decoded.rj], decoded.imm);
        if (IsMisalignedAccess(vaddr, MemWidthForKind(decoded.kind))) {
            RaiseTrap(ExceptionCode::ALE, inst_pc, vaddr, inst);
            stats_.IncInstructions();
            check_step();
            return;
        }

        std::uint64_t paddr = 0;
        if (!tlb_.Probe(vaddr, &paddr)) {
            const TranslateResult tr = mmu_.Translate(vaddr, IsStoreKind(decoded.kind), false);
            if (!tr.ok) {
                RaiseTrap(ExceptionFromMmuEcode(tr.ecode), inst_pc, vaddr, inst);
                stats_.IncInstructions();
                check_step();
                return;
            }
            paddr = tr.paddr;
            tlb_.Insert(vaddr, paddr);
        }

        try {
            switch (decoded.kind) {
            case InstKind::LdB:
                regs_[decoded.rd] = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int8_t>(memory_.Load8(paddr))));
                break;
            case InstKind::LdH:
                regs_[decoded.rd] = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(memory_.Load16(paddr))));
                break;
            case InstKind::LdW:
                regs_[decoded.rd] = SignExt32(memory_.Load32(paddr));
                break;
            case InstKind::LdBU:
                regs_[decoded.rd] = memory_.Load8(paddr);
                break;
            case InstKind::LdHU:
                regs_[decoded.rd] = memory_.Load16(paddr);
                break;
            case InstKind::StB:
                memory_.Store8(paddr, static_cast<std::uint8_t>(regs_[decoded.rd]));
                break;
            case InstKind::StH:
                memory_.Store16(paddr, static_cast<std::uint16_t>(regs_[decoded.rd]));
                break;
            case InstKind::StW:
                memory_.Store32(paddr, static_cast<std::uint32_t>(regs_[decoded.rd]));
                break;
            default:
                break;
            }
            pc_ = inst_pc + 4;
        } catch (const std::exception&) {
            RaiseTrap(ExceptionCode::ADEM, inst_pc, paddr, inst);
        }

        stats_.IncInstructions();
        check_step();
        return;
    }

    ExecuteDecoded(decoded, inst_pc, regs_, memory_, csr_, &pc_, &halted_);
    if (decoded.kind == InstKind::Ertn) {
        const std::uint64_t prmd = csr_.Read(kCsrPrmd);
        std::uint64_t restored = csr_.Read(kCsrCrmd) & ~kLowModeBitsMask;
        restored |= (prmd & 0x3ULL);
        if ((prmd & kCrmdIeBit) != 0) {
            restored |= kCrmdIeBit;
        }
        csr_.Write(kCsrCrmd, restored);
        mmu_.SetPrivilegeLevel(static_cast<std::uint8_t>(restored & 0x3ULL));
    }
    stats_.IncInstructions();
    check_step();
}

void Cpu::StepOneCycleSingle() {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    try {
        UpdateTimerInterrupt();

        if (exception_.pending) {
            pc_ = TrapEntry();
            exception_.pending = false;
        }

        const std::uint64_t inst_pc = pc_;
        const std::uint32_t inst = FetchInst(inst_pc);
        ExecuteOne(inst_pc, inst);

        if (exception_.pending) {
            pc_ = TrapEntry();
            exception_.pending = false;
        }

        timer_.Tick();
        csr_.Write(kCsrTval, timer_.value());
        UpdateTimerInterrupt();

        stats_.IncCycles();
    } catch (const std::exception& ex) {
        RaiseTrap(ExceptionCode::ADEM, pc_, 0, 0);
        pc_ = TrapEntry();
        exception_.pending = false;
        LogWarn(std::string("runtime trap: ") + ex.what());
        stats_.IncCycles();
    }
}

void Cpu::StepOneCyclePipeline() {
    std::lock_guard<std::recursive_mutex> lock(state_mu_);
    try {
        UpdateTimerInterrupt();

        const IfId old_if = if_id_;
        const IdEx old_id = id_ex_;
        const ExMem old_ex = ex_mem_;
        const MemWb old_wb = mem_wb_;

        if (old_wb.valid) {
            trace_.Emit(TraceEvent{
                old_wb.pc,
                old_wb.inst,
                FormatInstruction(old_wb.inst, old_wb.decoded),
            });

            if (old_wb.reg_write && old_wb.dest_reg != 0) {
                regs_[old_wb.dest_reg] = old_wb.write_data;
            }
            regs_[0] = 0;

            stats_.IncInstructions();

            if (!difftest_.CheckStep(old_wb.pc, regs_, SnapshotDiffCsrs(csr_))) {
                halted_ = true;
                LogError(std::string("difftest mismatch: ") + difftest_.last_error());
            }

            if (old_wb.halt) {
                halted_ = true;
            }
        }

        MemWb next_wb{};
        if (old_ex.valid) {
            next_wb.valid = true;
            next_wb.pc = old_ex.pc;
            next_wb.inst = old_ex.inst;
            next_wb.decoded = old_ex.decoded;
            next_wb.dest_reg = old_ex.dest_reg;
            next_wb.reg_write = old_ex.reg_write;
            next_wb.halt = old_ex.halt;

            std::uint64_t wb_data = old_ex.alu_result;

            if (old_ex.mem_read) {
                try {
                    const std::uint64_t vaddr = old_ex.alu_result;
                    if (IsMisalignedAccess(vaddr, old_ex.mem_width)) {
                        RaiseTrap(ExceptionCode::ALE, old_ex.pc, vaddr, old_ex.inst);
                        next_wb.valid = false;
                        throw std::runtime_error("misaligned load");
                    }

                    std::uint64_t addr = 0;
                    if (!tlb_.Probe(vaddr, &addr)) {
                        const TranslateResult tr = mmu_.Translate(vaddr, false, false);
                        if (!tr.ok) {
                            RaiseTrap(ExceptionFromMmuEcode(tr.ecode), old_ex.pc, vaddr, old_ex.inst);
                            next_wb.valid = false;
                            throw std::runtime_error("tlb miss on load");
                        }
                        addr = tr.paddr;
                        tlb_.Insert(vaddr, addr);
                    }

                    switch (old_ex.mem_width) {
                    case 1: {
                        const std::uint8_t v = memory_.Load8(addr);
                        wb_data = old_ex.load_unsigned ? static_cast<std::uint64_t>(v)
                                                       : static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int8_t>(v)));
                        break;
                    }
                    case 2: {
                        const std::uint16_t v = memory_.Load16(addr);
                        wb_data = old_ex.load_unsigned ? static_cast<std::uint64_t>(v)
                                                       : static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int16_t>(v)));
                        break;
                    }
                    case 4: {
                        const std::uint32_t v = memory_.Load32(addr);
                        wb_data = SignExt32(v);
                        break;
                    }
                    default:
                        break;
                    }
                } catch (const std::exception&) {
                    if (!exception_.pending) {
                        RaiseTrap(ExceptionCode::ADEM, old_ex.pc, old_ex.alu_result, old_ex.inst);
                    }
                    next_wb.valid = false;
                }
            }

            if (old_ex.mem_write) {
                try {
                    const std::uint64_t vaddr = old_ex.alu_result;
                    if (IsMisalignedAccess(vaddr, old_ex.mem_width)) {
                        RaiseTrap(ExceptionCode::ALE, old_ex.pc, vaddr, old_ex.inst);
                        throw std::runtime_error("misaligned store");
                    }

                    std::uint64_t addr = 0;
                    if (!tlb_.Probe(vaddr, &addr)) {
                        const TranslateResult tr = mmu_.Translate(vaddr, true, false);
                        if (!tr.ok) {
                            RaiseTrap(ExceptionFromMmuEcode(tr.ecode), old_ex.pc, vaddr, old_ex.inst);
                            throw std::runtime_error("tlb miss on store");
                        }
                        addr = tr.paddr;
                        tlb_.Insert(vaddr, addr);
                    }

                    switch (old_ex.mem_width) {
                    case 1:
                        memory_.Store8(addr, static_cast<std::uint8_t>(old_ex.store_data));
                        break;
                    case 2:
                        memory_.Store16(addr, static_cast<std::uint16_t>(old_ex.store_data));
                        break;
                    case 4:
                        memory_.Store32(addr, static_cast<std::uint32_t>(old_ex.store_data));
                        break;
                    default:
                        break;
                    }
                } catch (const std::exception&) {
                    if (!exception_.pending) {
                        RaiseTrap(ExceptionCode::ADEM, old_ex.pc, old_ex.alu_result, old_ex.inst);
                    }
                }
            }

            next_wb.write_data = wb_data;
        }

        ExMem next_ex{};
        if (old_id.valid && !exception_.pending) {
            next_ex.valid = true;
            next_ex.pc = old_id.pc;
            next_ex.inst = old_id.inst;
            next_ex.decoded = old_id.decoded;
            next_ex.dest_reg = DestRegForKind(old_id.decoded);
            next_ex.reg_write = WritesRegKind(old_id.decoded.kind);
            next_ex.mem_read = IsLoadKind(old_id.decoded.kind);
            next_ex.mem_write = IsStoreKind(old_id.decoded.kind);
            next_ex.mem_width = MemWidthForKind(old_id.decoded.kind);
            next_ex.load_unsigned = IsUnsignedLoad(old_id.decoded.kind);
            next_ex.store_data = old_id.store_data;
            next_ex.alu_result = 0;

            const auto& d = old_id.decoded;
            switch (d.kind) {
            case InstKind::Nop:
                break;
            case InstKind::AddW:
                next_ex.alu_result = SignExt32(static_cast<std::uint32_t>(old_id.op_a) + static_cast<std::uint32_t>(old_id.op_b));
                break;
            case InstKind::SubW:
                next_ex.alu_result = SignExt32(static_cast<std::uint32_t>(old_id.op_a) - static_cast<std::uint32_t>(old_id.op_b));
                break;
            case InstKind::Slt:
                next_ex.alu_result = static_cast<std::int64_t>(old_id.op_a) < static_cast<std::int64_t>(old_id.op_b) ? 1 : 0;
                break;
            case InstKind::Sltu:
                next_ex.alu_result = old_id.op_a < old_id.op_b ? 1 : 0;
                break;
            case InstKind::Slti:
                next_ex.alu_result = static_cast<std::int64_t>(old_id.op_a) < static_cast<std::int64_t>(d.imm) ? 1 : 0;
                break;
            case InstKind::Sltui:
                next_ex.alu_result = old_id.op_a < static_cast<std::uint64_t>(static_cast<std::int64_t>(d.imm)) ? 1 : 0;
                break;
            case InstKind::AddiW:
                next_ex.alu_result = SignExt32(static_cast<std::uint32_t>(old_id.op_a) + static_cast<std::uint32_t>(d.imm));
                break;
            case InstKind::Nor:
                next_ex.alu_result = ~(old_id.op_a | old_id.op_b);
                break;
            case InstKind::And:
                next_ex.alu_result = old_id.op_a & old_id.op_b;
                break;
            case InstKind::Or:
                next_ex.alu_result = old_id.op_a | old_id.op_b;
                break;
            case InstKind::Xor:
                next_ex.alu_result = old_id.op_a ^ old_id.op_b;
                break;
            case InstKind::SllW:
                next_ex.alu_result = SignExt32(static_cast<std::uint32_t>(old_id.op_a) << (old_id.op_b & 0x1F));
                break;
            case InstKind::SrlW:
                next_ex.alu_result = SignExt32(static_cast<std::uint32_t>(old_id.op_a) >> (old_id.op_b & 0x1F));
                break;
            case InstKind::SraW:
                next_ex.alu_result = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(static_cast<std::uint32_t>(old_id.op_a)) >> (old_id.op_b & 0x1F)));
                break;
            case InstKind::SlliW:
                next_ex.alu_result = SignExt32(static_cast<std::uint32_t>(old_id.op_a) << (d.uimm & 0x1F));
                break;
            case InstKind::SrliW:
                next_ex.alu_result = SignExt32(static_cast<std::uint32_t>(old_id.op_a) >> (d.uimm & 0x1F));
                break;
            case InstKind::SraiW:
                next_ex.alu_result = static_cast<std::uint64_t>(static_cast<std::int64_t>(static_cast<std::int32_t>(static_cast<std::uint32_t>(old_id.op_a)) >> (d.uimm & 0x1F)));
                break;
            case InstKind::Andi:
                next_ex.alu_result = old_id.op_a & d.uimm;
                break;
            case InstKind::Ori:
                next_ex.alu_result = old_id.op_a | d.uimm;
                break;
            case InstKind::Xori:
                next_ex.alu_result = old_id.op_a ^ d.uimm;
                break;
            case InstKind::LdB:
            case InstKind::LdH:
            case InstKind::LdW:
            case InstKind::LdBU:
            case InstKind::LdHU:
            case InstKind::StB:
            case InstKind::StH:
            case InstKind::StW:
                next_ex.alu_result = AddSignedOffset(old_id.op_a, d.imm);
                break;
            case InstKind::Beqz:
                next_ex.branch_taken = (old_id.op_a == 0);
                next_ex.branch_target = old_id.pc + static_cast<std::int64_t>(d.imm);
                break;
            case InstKind::Bnez:
                next_ex.branch_taken = (old_id.op_a != 0);
                next_ex.branch_target = old_id.pc + static_cast<std::int64_t>(d.imm);
                break;
            case InstKind::Beq:
                next_ex.branch_taken = (old_id.op_a == old_id.op_b);
                next_ex.branch_target = old_id.pc + static_cast<std::int64_t>(d.imm);
                break;
            case InstKind::Bne:
                next_ex.branch_taken = (old_id.op_a != old_id.op_b);
                next_ex.branch_target = old_id.pc + static_cast<std::int64_t>(d.imm);
                break;
            case InstKind::B:
                next_ex.branch_taken = true;
                next_ex.branch_target = old_id.pc + static_cast<std::int64_t>(d.imm);
                next_ex.reg_write = false;
                break;
            case InstKind::Bl:
                next_ex.branch_taken = true;
                next_ex.branch_target = old_id.pc + static_cast<std::int64_t>(d.imm);
                next_ex.alu_result = old_id.pc + 4;
                break;
            case InstKind::Jirl:
                next_ex.branch_taken = true;
                next_ex.branch_target = AddSignedOffset(old_id.op_a, d.imm);
                next_ex.alu_result = old_id.pc + 4;
                break;
            case InstKind::Csrrd:
                next_ex.alu_result = csr_.Read(d.csr_num);
                break;
            case InstKind::Csrwr: {
                const std::uint64_t old = csr_.Read(d.csr_num);
                csr_.Write(d.csr_num, old_id.op_a);
                if (d.csr_num == kCsrTcfg) {
                    const bool en = (old_id.op_a & 0x1ULL) != 0;
                    const bool periodic = (old_id.op_a & 0x2ULL) != 0;
                    const std::uint64_t init = old_id.op_a >> 2;
                    timer_.Configure(en ? (init == 0 ? 1 : init) : 0, periodic);
                    csr_.Write(kCsrTval, timer_.value());
                } else if (d.csr_num == kCsrTiclr) {
                    timer_.ClearInterrupt();
                    csr_.Write(kCsrEstat, csr_.Read(kCsrEstat) & ~kEstatIs11Bit);
                }
                next_ex.alu_result = old;
                break;
            }
            case InstKind::Csrxchg: {
                const std::uint64_t old = csr_.Read(d.csr_num);
                const std::uint64_t mask = old_id.op_b;
                const std::uint64_t merged = (old & ~mask) | (old_id.op_a & mask);
                csr_.Write(d.csr_num, merged);
                if (d.csr_num == kCsrTcfg) {
                    const bool en = (merged & 0x1ULL) != 0;
                    const bool periodic = (merged & 0x2ULL) != 0;
                    const std::uint64_t init = merged >> 2;
                    timer_.Configure(en ? (init == 0 ? 1 : init) : 0, periodic);
                    csr_.Write(kCsrTval, timer_.value());
                } else if (d.csr_num == kCsrTiclr) {
                    timer_.ClearInterrupt();
                    csr_.Write(kCsrEstat, csr_.Read(kCsrEstat) & ~kEstatIs11Bit);
                }
                next_ex.alu_result = old;
                break;
            }
            case InstKind::Ertn:
                next_ex.branch_taken = true;
                next_ex.branch_target = csr_.Read(0x6);
                {
                    const std::uint64_t prmd = csr_.Read(kCsrPrmd);
                    std::uint64_t restored = csr_.Read(kCsrCrmd) & ~kLowModeBitsMask;
                    restored |= (prmd & 0x3ULL);
                    if ((prmd & kCrmdIeBit) != 0) {
                        restored |= kCrmdIeBit;
                    }
                    csr_.Write(kCsrCrmd, restored);
                    mmu_.SetPrivilegeLevel(static_cast<std::uint8_t>(restored & 0x3ULL));
                }
                next_ex.reg_write = false;
                next_ex.redirect = true;
                next_ex.redirect_pc = next_ex.branch_target;
                break;
            case InstKind::Syscall:
                RaiseTrap(ExceptionCode::Syscall, old_id.pc, 0, old_id.inst);
                next_ex.reg_write = false;
                next_ex.redirect = true;
                next_ex.redirect_pc = TrapEntry();
                break;
            case InstKind::Break:
                next_ex.reg_write = false;
                next_ex.halt = true;
                break;
            case InstKind::Illegal:
                RaiseTrap(ExceptionCode::Invalid, old_id.pc, 0, old_id.inst);
                next_ex.reg_write = false;
                next_ex.redirect = true;
                next_ex.redirect_pc = TrapEntry();
                break;
            default:
                break;
            }

            if (IsConditionalBranchKind(d.kind) || d.kind == InstKind::B ||
                d.kind == InstKind::Bl || d.kind == InstKind::Jirl) {
                stats_.IncBranchTotal();

                const bool pred_taken = old_id.predicted_taken;
                const std::uint64_t pred_target = old_id.predicted_target;
                const bool actual_taken = next_ex.branch_taken;
                const std::uint64_t actual_target = next_ex.branch_target;

                const bool hit = (actual_taken == pred_taken) &&
                                 (!actual_taken || pred_target == actual_target);
                if (hit) {
                    stats_.IncBranchHit();
                } else {
                    next_ex.redirect = true;
                    next_ex.redirect_pc = actual_taken ? actual_target : (old_id.pc + 4);
                }

                if (IsConditionalBranchKind(d.kind)) {
                    bp_.Update(old_id.pc, actual_taken);
                }
            }
        }

        const bool trap_flush = exception_.pending;
        const bool flush = trap_flush || (next_ex.valid && next_ex.redirect);
        const std::uint64_t flush_pc = trap_flush ? TrapEntry() : next_ex.redirect_pc;
        if (trap_flush) {
            exception_.pending = false;
        }

        IdEx next_id{};
        bool stall = false;

        auto read_operand = [&](std::uint8_t reg) -> std::uint64_t {
            if (reg == 0) {
                return 0;
            }
            if (old_ex.valid && old_ex.reg_write && old_ex.dest_reg == reg && !old_ex.mem_read) {
                return old_ex.alu_result;
            }
            if (next_wb.valid && next_wb.reg_write && next_wb.dest_reg == reg) {
                return next_wb.write_data;
            }
            if (old_wb.valid && old_wb.reg_write && old_wb.dest_reg == reg) {
                return old_wb.write_data;
            }
            return regs_[reg];
        };

        if (!flush && old_if.valid) {
            const DecodedInst d = DecodeInstruction(old_if.inst);
            std::uint8_t src1 = 0;
            std::uint8_t src2 = 0;
            std::uint8_t src_store = 0;
            bool use_src1 = false;
            bool use_src2 = false;
            bool use_store = false;

            switch (d.kind) {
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
                use_src1 = true;
                use_src2 = true;
                src1 = d.rj;
                src2 = d.rk;
                break;
            case InstKind::AddiW:
            case InstKind::Slti:
            case InstKind::Sltui:
            case InstKind::Andi:
            case InstKind::Ori:
            case InstKind::Xori:
            case InstKind::SlliW:
            case InstKind::SrliW:
            case InstKind::SraiW:
            case InstKind::LdB:
            case InstKind::LdH:
            case InstKind::LdW:
            case InstKind::LdBU:
            case InstKind::LdHU:
            case InstKind::Beqz:
            case InstKind::Bnez:
            case InstKind::Jirl:
                use_src1 = true;
                src1 = d.rj;
                break;
            case InstKind::StB:
            case InstKind::StH:
            case InstKind::StW:
                use_src1 = true;
                use_store = true;
                src1 = d.rj;
                src_store = d.rd;
                break;
            case InstKind::Beq:
            case InstKind::Bne:
                use_src1 = true;
                use_src2 = true;
                src1 = d.rj;
                src2 = d.rd;
                break;
            case InstKind::Csrwr:
                use_src1 = true;
                src1 = d.rd;
                break;
            case InstKind::Csrxchg:
                use_src1 = true;
                use_src2 = true;
                src1 = d.rd;
                src2 = d.rj;
                break;
            default:
                break;
            }

            if (old_id.valid && IsLoadKind(old_id.decoded.kind)) {
                const std::uint8_t load_dest = DestRegForKind(old_id.decoded);
                if (load_dest != 0 && ((use_src1 && src1 == load_dest) ||
                                       (use_src2 && src2 == load_dest) ||
                                       (use_store && src_store == load_dest))) {
                    stall = true;
                }
            }

            if (!stall) {
                next_id.valid = true;
                next_id.pc = old_if.pc;
                next_id.inst = old_if.inst;
                next_id.decoded = d;
                next_id.predicted_taken = old_if.predicted_taken;
                next_id.predicted_target = old_if.predicted_target;
                next_id.src1 = src1;
                next_id.src2 = src2;
                next_id.src1_valid = use_src1;
                next_id.src2_valid = use_src2;
                next_id.op_a = use_src1 ? read_operand(src1) : 0;
                next_id.op_b = use_src2 ? read_operand(src2) : 0;
                next_id.store_data = use_store ? read_operand(src_store) : 0;
            }
        }

        IfId next_if{};
        std::uint64_t next_pc = pc_;
        if (flush) {
            next_if = {};
            next_pc = flush_pc;
        } else if (stall) {
            next_if = old_if;
            next_pc = pc_;
        } else {
            const std::uint64_t fetch_pc = pc_;
            const std::uint32_t fetched = FetchInst(fetch_pc);
            const DecodedInst fetched_dec = DecodeInstruction(fetched);

            bool pred_taken = false;
            std::uint64_t pred_target = fetch_pc + 4;

            switch (fetched_dec.kind) {
            case InstKind::Beqz:
            case InstKind::Bnez:
            case InstKind::Beq:
            case InstKind::Bne:
                pred_taken = bp_.Predict(fetch_pc);
                pred_target = fetch_pc + static_cast<std::int64_t>(fetched_dec.imm);
                break;
            case InstKind::B:
            case InstKind::Bl:
                pred_taken = true;
                pred_target = fetch_pc + static_cast<std::int64_t>(fetched_dec.imm);
                break;
            default:
                break;
            }

            next_if.pc = fetch_pc;
            next_if.inst = fetched;
            next_if.predicted_taken = pred_taken;
            next_if.predicted_target = pred_target;
            next_if.valid = true;
            next_pc = pred_taken ? pred_target : (fetch_pc + 4);
        }

        mem_wb_ = next_wb;
        ex_mem_ = next_ex;
        id_ex_ = next_id;
        if_id_ = next_if;
        pc_ = next_pc;

        timer_.Tick();
        csr_.Write(kCsrTval, timer_.value());
        UpdateTimerInterrupt();
        stats_.IncCycles();
    } catch (const std::exception& ex) {
        RaiseTrap(ExceptionCode::ADEM, pc_, 0, 0);
        pc_ = TrapEntry();
        exception_.pending = false;
        LogWarn(std::string("runtime trap: ") + ex.what());
        stats_.IncCycles();
    }
}

void Cpu::RaiseTrap(ExceptionCode code, std::uint64_t fault_pc, std::uint64_t badv, std::uint32_t bad_inst) {
    exception_.pending = true;
    exception_.is_interrupt = (code == ExceptionCode::TimerInterrupt);
    exception_.ecode = static_cast<std::uint32_t>(code);
    exception_.fault_pc = fault_pc;
    exception_.badv = badv;
    exception_.bad_inst = bad_inst;

    csr_.Write(kCsrEra, fault_pc);
    if (badv != 0) {
        csr_.Write(kCsrBadv, badv);
    }
    if (bad_inst != 0) {
        csr_.Write(kCsrBadi, bad_inst);
    }

    std::uint64_t estat = csr_.Read(kCsrEstat);
    estat = (estat & ~0x3FULL) | (static_cast<std::uint64_t>(exception_.ecode) & 0x3FULL);
    csr_.Write(kCsrEstat, estat);

    const std::uint64_t old_crmd = csr_.Read(kCsrCrmd);
    std::uint64_t prmd = csr_.Read(kCsrPrmd);
    prmd = (prmd & ~kLowModeBitsMask) | (old_crmd & kLowModeBitsMask);
    csr_.Write(kCsrPrmd, prmd);

    const std::uint64_t new_crmd = old_crmd & ~kLowModeBitsMask;
    csr_.Write(kCsrCrmd, new_crmd);
    mmu_.SetPrivilegeLevel(0);
}

std::uint64_t Cpu::TrapEntry() const {
    return csr_.Read(kCsrEentry);
}

bool Cpu::TimerInterruptEnabled() const {
    const bool ie = (csr_.Read(kCsrCrmd) & kCrmdIeBit) != 0;
    const bool lie11 = (csr_.Read(kCsrEcfg) & kEcfgLIE11Bit) != 0;
    return ie && lie11;
}

void Cpu::UpdateTimerInterrupt() {
    if (timer_.interrupt_pending()) {
        csr_.Write(kCsrEstat, csr_.Read(kCsrEstat) | kEstatIs11Bit);
        if (!exception_.pending && TimerInterruptEnabled()) {
            RaiseTrap(ExceptionCode::TimerInterrupt, pc_, 0, 0);
        }
    }
}

}  // namespace mycpu
