#pragma once

#include "cpu/csr.h"
#include "cpu/exception.h"
#include "cpu/pipeline.h"
#include "cpu/branch_predictor.h"
#include "debug/difftest.h"
#include "debug/gdb_stub.h"
#include "debug/stats.h"
#include "debug/trace.h"
#include "device/timer.h"
#include "device/uart.h"
#include "mem/elf_loader.h"
#include "mem/icache.h"
#include "mem/memory.h"
#include "mem/mmu.h"
#include "mem/tlb.h"

#include <array>
#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

namespace mycpu {

class Cpu {
public:
    explicit Cpu(std::uint64_t mem_size_bytes);

    void Configure(bool trace_enabled, bool stats_enabled);
    bool EnableDiffTestDump(const std::string& path, std::string* error);
    bool EnableDiffTestCompare(const std::string& path, std::string* error);
    bool FinalizeDiffTest(std::string* error) const;
    bool StartGdbStub(int port, std::string* error);
    void StopGdbStub();
    std::string GdbStatus() const;
    bool LoadElf(const std::string& path, std::string* error);
    void LoadRawProgram(const std::vector<std::uint32_t>& words, std::uint64_t start_pc);
    void Reset();
    void Run(bool pipeline_mode, std::uint64_t max_cycles);
    void PrintStats() const;

    std::uint64_t ReadReg(std::size_t idx) const;
    void WriteReg(std::size_t idx, std::uint64_t value);
    std::uint8_t ReadMem8(std::uint64_t paddr) const;
    void WriteMem8(std::uint64_t paddr, std::uint8_t value);
    std::uint32_t ReadMem32(std::uint64_t paddr) const;
    void WriteMem32(std::uint64_t paddr, std::uint32_t value);
    std::uint64_t ReadCsr(std::uint16_t addr) const;
    void WriteCsr(std::uint16_t addr, std::uint64_t value);
    std::uint64_t ReadPc() const;
    void WritePc(std::uint64_t value);
    std::uint64_t ram_base() const;

private:
    void StepOneCycleSingle();
    void StepOneCyclePipeline();
    void RaiseTrap(ExceptionCode code, std::uint64_t fault_pc, std::uint64_t badv, std::uint32_t bad_inst);
    std::uint64_t TrapEntry() const;
    bool TimerInterruptEnabled() const;
    void UpdateTimerInterrupt();

    std::uint32_t FetchInst(std::uint64_t pc);
    void ExecuteOne(std::uint64_t inst_pc, std::uint32_t inst);

    Memory memory_;
    Uart uart_;
    Timer timer_;
    Mmu mmu_;
    Tlb tlb_;
    ICache icache_;

    TraceLogger trace_;
    Stats stats_;
    DiffTest difftest_;
    GdbStub gdb_stub_;

    CsrFile csr_;
    BranchPredictor bp_;
    ExceptionState exception_;
    ElfLoader loader_;

    std::array<std::uint64_t, 32> regs_{};
    std::uint64_t pc_ = 0;
    std::uint64_t entry_pc_ = 0;
    bool halted_ = false;
    bool print_stats_ = false;
    mutable std::recursive_mutex state_mu_;

    IfId if_id_;
    IdEx id_ex_;
    ExMem ex_mem_;
    MemWb mem_wb_;
};

}  // namespace mycpu
