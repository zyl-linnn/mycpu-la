#include "cli/options.h"
#include "cpu/cpu.h"
#include "mem/memory.h"
#include "util/log.h"

#include <array>
#include <algorithm>
#include <deque>
#include <cctype>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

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

std::uint32_t EncRrr(std::uint32_t op17, std::uint8_t rd, std::uint8_t rj, std::uint8_t rk) {
    return (op17 << 15) | (static_cast<std::uint32_t>(rk) << 10) |
           (static_cast<std::uint32_t>(rj) << 5) | static_cast<std::uint32_t>(rd);
}

std::uint32_t EncRrI12(std::uint32_t op10, std::uint8_t rd, std::uint8_t rj, std::int32_t imm) {
    return (op10 << 22) | ((static_cast<std::uint32_t>(imm) & 0xFFFU) << 10) |
           (static_cast<std::uint32_t>(rj) << 5) | static_cast<std::uint32_t>(rd);
}

std::uint32_t EncRrOff16(std::uint32_t op6, std::uint8_t rj, std::uint8_t rd, std::int32_t byte_off) {
    const std::int32_t off = byte_off >> 2;
    return (op6 << 26) | ((static_cast<std::uint32_t>(off) & 0xFFFFU) << 10) |
           (static_cast<std::uint32_t>(rj) << 5) | static_cast<std::uint32_t>(rd);
}

std::uint32_t EncOff26(std::uint32_t op6, std::int32_t byte_off) {
    const std::int32_t off = byte_off >> 2;
    return (op6 << 26) | (static_cast<std::uint32_t>(off) & 0x03FFFFFFU);
}

std::uint32_t EncROffs21(std::uint32_t op6, std::uint8_t rj, std::int32_t byte_off) {
    const std::int32_t off = byte_off >> 2;
    const std::uint32_t u = static_cast<std::uint32_t>(off) & 0x001FFFFFU;
    const std::uint32_t lo5 = u & 0x1F;
    const std::uint32_t hi16 = (u >> 5) & 0xFFFF;
    return (op6 << 26) | (hi16 << 10) | (static_cast<std::uint32_t>(rj) << 5) | lo5;
}

std::uint32_t EncCsrrd(std::uint16_t csr, std::uint8_t rd) {
    return (0x04U << 24) | (static_cast<std::uint32_t>(csr) << 10) | rd;
}

std::uint32_t EncCsrwr(std::uint16_t csr, std::uint8_t rd) {
    return (0x04U << 24) | (static_cast<std::uint32_t>(csr) << 10) | (1U << 5) | rd;
}

std::uint32_t EncCsrxchg(std::uint16_t csr, std::uint8_t rd, std::uint8_t rj) {
    return (0x04U << 24) | (static_cast<std::uint32_t>(csr) << 10) |
           (static_cast<std::uint32_t>(rj) << 5) | rd;
}

std::string TrimDiffLineToLegacyPcGpr(const std::string& line) {
    std::size_t commas = 0;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == ',') {
            ++commas;
            if (commas == 33) {
                return line.substr(0, i);
            }
        }
    }
    return line;
}

std::vector<std::string> SplitCsvFields(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const auto comma = line.find(',', start);
        if (comma == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, comma - start));
        start = comma + 1;
    }
    return fields;
}

std::string TrimWs(const std::string& s) {
    const auto begin = s.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return "";
    }
    const auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(begin, end - begin + 1);
}

bool ParseU64Token(const std::string& token, std::uint64_t* out) {
    if (out == nullptr) {
        return false;
    }
    const std::string t = TrimWs(token);
    if (t.empty()) {
        return false;
    }
    try {
        std::size_t pos = 0;
        int base = 10;
        if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
            base = 16;
        }
        const std::uint64_t v = std::stoull(t, &pos, base);
        if (pos != t.size()) {
            return false;
        }
        *out = v;
        return true;
    } catch (...) {
        return false;
    }
}

bool ParseInitStateLine(
    const std::string& line,
    std::uint64_t* pc,
    std::array<std::uint64_t, 32>* regs,
    std::array<std::uint64_t, 8>* csrs,
    std::array<bool, 8>* csr_valid,
    std::string* error) {
    if (pc == nullptr || regs == nullptr || csrs == nullptr || csr_valid == nullptr) {
        if (error != nullptr) {
            *error = "invalid parse buffers";
        }
        return false;
    }

    std::string flat = line;
    for (char& c : flat) {
        if (c == ',') {
            c = ' ';
        }
    }

    regs->fill(0);
    csrs->fill(0);
    csr_valid->fill(false);
    std::array<bool, 32> have_regs{};
    bool have_pc = false;

    std::istringstream iss(flat);
    std::string tok;
    while (iss >> tok) {
        const auto eq = tok.find('=');
        if (eq == std::string::npos || eq == 0 || eq + 1 >= tok.size()) {
            continue;
        }

        std::string key = tok.substr(0, eq);
        for (char& c : key) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }

        std::uint64_t value = 0;
        if (!ParseU64Token(tok.substr(eq + 1), &value)) {
            if (error != nullptr) {
                *error = "invalid value in init-state token: " + tok;
            }
            return false;
        }

        if (key == "pc") {
            *pc = value;
            have_pc = true;
            continue;
        }

        if (key.size() >= 2 && (key[0] == 'r' || key[0] == 'x')) {
            std::size_t idx = 0;
            bool ok = true;
            for (std::size_t i = 1; i < key.size(); ++i) {
                if (!std::isdigit(static_cast<unsigned char>(key[i]))) {
                    ok = false;
                    break;
                }
                idx = idx * 10 + static_cast<std::size_t>(key[i] - '0');
            }
            if (ok && idx < 32) {
                (*regs)[idx] = value;
                have_regs[idx] = true;
                continue;
            }
        }

        std::size_t csr_idx = 0;
        bool known_csr = true;
        if (key == "crmd") {
            csr_idx = 0;
        } else if (key == "prmd") {
            csr_idx = 1;
        } else if (key == "ecfg") {
            csr_idx = 2;
        } else if (key == "estat") {
            csr_idx = 3;
        } else if (key == "era") {
            csr_idx = 4;
        } else if (key == "eentry") {
            csr_idx = 5;
        } else if (key == "pgdl") {
            csr_idx = 6;
        } else if (key == "tcfg") {
            csr_idx = 7;
        } else {
            known_csr = false;
        }

        if (known_csr) {
            (*csrs)[csr_idx] = value;
            (*csr_valid)[csr_idx] = true;
        }
    }

    if (!have_pc) {
        if (error != nullptr) {
            *error = "init-state line is missing pc=";
        }
        return false;
    }

    for (std::size_t i = 0; i < have_regs.size(); ++i) {
        if (!have_regs[i]) {
            if (error != nullptr) {
                *error = "init-state line is missing r" + std::to_string(i);
            }
            return false;
        }
    }

    return true;
}

bool LoadInitStateFile(
    const std::string& path,
    std::uint64_t* pc,
    std::array<std::uint64_t, 32>* regs,
    std::array<std::uint64_t, 8>* csrs,
    std::array<bool, 8>* csr_valid,
    std::string* error) {
    std::ifstream in(path);
    if (!in) {
        if (error != nullptr) {
            *error = "failed to open init-state file: " + path;
        }
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        const std::string t = TrimWs(line);
        if (t.empty() || t[0] == '#') {
            continue;
        }
        return ParseInitStateLine(t, pc, regs, csrs, csr_valid, error);
    }

    if (error != nullptr) {
        *error = "init-state file has no usable line: " + path;
    }
    return false;
}

bool ApplyInitState(
    mycpu::Cpu* cpu,
    std::uint64_t pc,
    const std::array<std::uint64_t, 32>& regs,
    const std::array<std::uint64_t, 8>& csrs,
    const std::array<bool, 8>& csr_valid,
    std::string* error) {
    if (cpu == nullptr) {
        if (error != nullptr) {
            *error = "cpu is null";
        }
        return false;
    }

    if (cpu->ReadPc() != pc) {
        if (error != nullptr) {
            std::ostringstream oss;
            oss << "init-state pc mismatch: expected 0x" << std::hex << pc
                << " but simulator reset pc is 0x" << cpu->ReadPc();
            *error = oss.str();
        }
        return false;
    }

    for (std::size_t i = 0; i < regs.size(); ++i) {
        cpu->WriteReg(i, regs[i]);
    }

    static constexpr std::array<std::uint16_t, 8> kDiffCsrAddrs = {
        kCsrCrmd,
        kCsrPrmd,
        kCsrEcfg,
        kCsrEstat,
        kCsrEra,
        kCsrEentry,
        kCsrPgdl,
        kCsrTcfg,
    };
    for (std::size_t i = 0; i < kDiffCsrAddrs.size(); ++i) {
        if (csr_valid[i]) {
            cpu->WriteCsr(kDiffCsrAddrs[i], csrs[i]);
        }
    }

    return true;
}

std::string BuildKeyValueLineFromExtCsv(
    const std::string& line,
    const std::array<bool, 8>* csr_mask = nullptr) {
    const std::vector<std::string> f = SplitCsvFields(line);
    if (f.size() < 33) {
        return "";
    }

    std::ostringstream oss;
    oss << "pc=" << f[0];
    for (std::size_t i = 0; i < 32; ++i) {
        oss << " r" << i << "=" << f[i + 1];
    }

    if (f.size() >= 41) {
        static constexpr const char* kCsrNames[8] = {
            "crmd", "prmd", "ecfg", "estat", "era", "eentry", "pgdl", "tcfg"
        };
        for (std::size_t i = 0; i < 8; ++i) {
            if (csr_mask == nullptr || (*csr_mask)[i]) {
                oss << " " << kCsrNames[i] << "=" << f[33 + i];
            }
        }
    }
    return oss.str();
}

bool RunSelfTestTimerInterruptGated() {
    mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
    cpu.Configure(false, false);
    const auto base = cpu.ram_base();
    cpu.LoadRawProgram({
        EncRrI12(0x0A, 6, 6, 1),          // heartbeat loop body
        EncOff26(0x14, -4),               // loop
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        EncRrI12(0x0A, 7, 0, 9),          // interrupt handler
        EncOff26(0x14, 0),                // loop forever
    }, base);
    cpu.Reset();
    cpu.WriteCsr(kCsrEentry, base + 16 * 4);
    cpu.WriteCsr(kCsrCrmd, 0ULL);         // CRMD.IE disabled
    cpu.WriteCsr(kCsrEcfg, 1ULL << 11);   // ECFG.LIE[11]
    cpu.WriteCsr(kCsrTcfg, (6ULL << 2) | 0x1ULL);  // one-shot timer, init=6
    cpu.Run(false, 128);

    const bool case_ok = cpu.ReadReg(7) == 0 && ((cpu.ReadCsr(kCsrEstat) & (1ULL << 11)) != 0);
    mycpu::LogInfo(std::string("[selftest] timer_interrupt_gated_single: ") + (case_ok ? "PASS" : "FAIL"));
    return case_ok;
}

bool RunSelfTestTrapPriorityOverBranchPipeline() {
    mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
    cpu.Configure(false, false);
    const auto base = cpu.ram_base();
    cpu.LoadRawProgram({
        EncRrI12(0x0A, 1, 0, 1),          // retire one normal inst first
        0x002B0000,                       // syscall
        EncOff26(0x14, 32),               // branch to bad-path (must be flushed)
        EncRrI12(0x0A, 2, 0, 5),          // must be flushed
        0x03400000,
        0x03400000,
        0x03400000,
        0x03400000,
        EncRrI12(0x0A, 3, 0, 11),         // trap handler entry
        EncOff26(0x14, 0),                // loop forever
        EncRrI12(0x0A, 3, 0, 99),         // bad path if trap loses priority
        0x002A0000,
    }, base);
    cpu.Reset();
    cpu.WriteCsr(kCsrEentry, base + 8 * 4);
    cpu.Run(true, 128);

    const bool case_ok = cpu.ReadReg(2) == 0 && cpu.ReadReg(3) == 11;
    mycpu::LogInfo(std::string("[selftest] trap_priority_over_branch_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    return case_ok;
}

bool RunSelfTestErtnRestorePrmdPipeline() {
    mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
    cpu.Configure(false, false);
    const auto base = cpu.ram_base();
    cpu.LoadRawProgram({
        0x06483800,                       // ertn
        EncRrI12(0x0A, 1, 0, 5),          // should be skipped if ertn redirects
        EncRrI12(0x0A, 2, 0, 9),          // should execute after return
        EncOff26(0x14, 0),                // self-loop to avoid tail fetch noise
    }, base);
    cpu.Reset();
    cpu.WriteCsr(kCsrCrmd, 0x0ULL);
    cpu.WriteCsr(kCsrPrmd, 0x7ULL);
    cpu.WriteCsr(kCsrEra, base + 8);
    cpu.Run(true, 64);

    const bool case_ok = cpu.ReadReg(1) == 0 && cpu.ReadReg(2) == 9 && ((cpu.ReadCsr(kCsrCrmd) & 0x7ULL) == 0x7ULL);
    if (!case_ok) {
        std::ostringstream oss;
        oss << "[selftest] ertn_restore_prmd_pipeline debug: r1=0x" << std::hex << cpu.ReadReg(1)
            << " r2=0x" << cpu.ReadReg(2)
            << " crmd=0x" << cpu.ReadCsr(kCsrCrmd)
            << " prmd=0x" << cpu.ReadCsr(kCsrPrmd)
            << " era=0x" << cpu.ReadCsr(kCsrEra)
            << " pc=0x" << cpu.ReadPc();
        mycpu::LogInfo(oss.str());
    }
    mycpu::LogInfo(std::string("[selftest] ertn_restore_prmd_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    return case_ok;
}

bool RunSelfTestAdefFromErtn() {
    auto run_case = [&](const char* label, bool pipeline_mode, std::uint64_t marker) {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            0x06483800,                       // ertn -> misaligned ERA
            0x002A0000,                       // should be skipped
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, marker),     // trap handler marker
            EncOff26(0x14, 0),                // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteCsr(kCsrCrmd, 0x0ULL);
        cpu.WriteCsr(kCsrPrmd, 0x0ULL);
        cpu.WriteCsr(kCsrEra, base + 2);
        cpu.WriteCsr(kCsrEentry, base + 6 * 4);
        cpu.Run(pipeline_mode, 64);

        const bool case_ok = cpu.ReadReg(4) == marker && ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 10);
        mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
        return case_ok;
    };

    bool ok = true;
    ok = ok && run_case("adef_from_ertn_single", false, 31ULL);
    ok = ok && run_case("adef_from_ertn_pipeline", true, 32ULL);
    return ok;
}

bool RunSelfTestSyscallOverIllegalPriority() {
    auto run_case = [&](const char* label, bool pipeline_mode, std::uint64_t marker) {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            0x002B0000,                       // syscall
            0xFFFFFFFFU,                      // illegal, should be flushed
            EncRrI12(0x0A, 2, 0, 77),         // should be skipped
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 5, 0, marker),     // trap handler marker
            EncOff26(0x14, 0),                // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteCsr(kCsrEentry, base + 5 * 4);
        cpu.Run(pipeline_mode, 64);

        const bool case_ok = cpu.ReadReg(5) == marker &&
                             cpu.ReadReg(2) == 0 &&
                             cpu.ReadCsr(kCsrEra) == base &&
                             cpu.ReadCsr(kCsrBadi) == 0x002B0000ULL &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 11);
        mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
        return case_ok;
    };

    bool ok = true;
    ok = ok && run_case("syscall_over_illegal_single", false, 37ULL);
    ok = ok && run_case("syscall_over_illegal_pipeline", true, 38ULL);
    return ok;
}

bool RunSelfTestCompareBranchLinkEdgePipeline() {
    mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
    cpu.Configure(false, false);
    const auto base = cpu.ram_base();
    cpu.LoadRawProgram({
        EncRrI12(0x0A, 8, 0, 1),          // addi.w r8, r0, 1
        EncRrI12(0x0A, 9, 0, -1),         // addi.w r9, r0, -1
        EncRrI12(0x08, 3, 8, 2),          // slti r3, r8, 2
        EncRrI12(0x09, 4, 8, -1),         // sltui r4, r8, -1
        EncRrI12(0x09, 5, 9, -1),         // sltui r5, r9, -1
        EncRrr(0x28, 6, 8, 9),            // nor r6, r8, r9
        EncROffs21(0x11, 3, 8),           // bnez r3, +8
        EncRrI12(0x0A, 7, 0, 9),          // skipped
        EncRrI12(0x0A, 7, 0, 7),          // branch target
        EncRrOff16(0x17, 8, 9, 8),        // bne r8, r9, +8
        EncRrI12(0x0A, 10, 0, 99),        // skipped by bne
        EncOff26(0x15, 8),                // bl +8
        EncRrI12(0x0A, 10, 0, 88),        // skipped by bl
        EncRrI12(0x0A, 11, 0, 11),        // branch target
        0x002A0000,                       // break
    }, base);
    cpu.Reset();
    cpu.Run(true, 128);

    const bool case_ok = cpu.ReadReg(3) == 1 && cpu.ReadReg(4) == 1 &&
                         cpu.ReadReg(5) == 0 && cpu.ReadReg(6) == 0 &&
                         cpu.ReadReg(7) == 7 && cpu.ReadReg(10) == 0 &&
                         cpu.ReadReg(11) == 11 && cpu.ReadReg(1) == (base + 48);
    mycpu::LogInfo(std::string("[selftest] compare_branch_link_edge_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    return case_ok;
}

bool RunSelfTestCsrxchgPipeline() {
    mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
    cpu.Configure(false, false);
    const auto base = cpu.ram_base();
    cpu.LoadRawProgram({
        EncCsrxchg(0x30, 3, 2),          // csrxchg r3, r2, SAVE0
        0x002A0000,                       // break
    }, base);
    cpu.Reset();
    cpu.WriteReg(2, 0xFFFF0000ULL);       // mask
    cpu.WriteReg(3, 0xABCD0000ULL);       // write value
    cpu.WriteCsr(0x30, 0x12345678ULL);    // initial SAVE0
    cpu.Run(true, 32);

    const bool case_ok = cpu.ReadReg(3) == 0x12345678ULL &&
                         cpu.ReadCsr(0x30) == 0xABCD5678ULL;
    mycpu::LogInfo(std::string("[selftest] csrxchg_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    return case_ok;
}

bool RunSelfTestMmuFetchPermissionPipeline() {
    auto run_case = [&](const char* label,
                        std::uint64_t pte_flags,
                        std::uint32_t expected_ecode,
                        std::uint64_t marker) {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0x12000;
        const std::uint64_t vaddr = 0x40000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | pte_flags;

        cpu.LoadRawProgram({
            EncRrI12(0x0A, 12, 0, 1024),     // addi.w r12, r0, 1024
            EncRrr(0x81, 12, 12, 20),        // slli.w r12, r12, 20
            EncRrOff16(0x13, 0, 12, 0),      // jirl r0, r12, 0
            EncRrI12(0x0A, 8, 0, 99),        // canary if jump fails
            0x002A0000,                      // break
            0x03400000,                      // nop
            0x03400000,                      // nop
            0x03400000,                      // nop
            EncRrI12(0x0A, 5, 0, marker),    // trap handler marker
            EncOff26(0x14, 0),               // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteMem32(ppage, 0x002A0000U);  // break if the mapped fetch is incorrectly allowed
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);      // PLV=3 (user)
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(5) == marker &&
                             cpu.ReadReg(8) == 0 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == expected_ecode);
        mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
        return case_ok;
    };

    bool ok = true;
    ok = ok && run_case("mmu_fetch_permission_pif_pipeline", 0x17ULL, 3, 19ULL);
    ok = ok && run_case("mmu_fetch_permission_ppi_pipeline", 0x0FULL, 7, 20ULL);
    return ok;
}

bool RunSelfTestMmuFetchTlbr() {
    auto run_case = [&](const char* label, bool pipeline_mode, std::uint64_t marker) {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t l2_table = base + 0x4000;
        const std::uint64_t vaddr = 0x40000000ULL;
        const std::uint64_t vpn = vaddr >> 12;
        const std::uint64_t l1_index = (vpn >> 9) & 0x1FFULL;
        const std::uint64_t l2_index = vpn & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l2_pte_addr = l2_table + (l2_index * 8ULL);
        const std::uint64_t l1_pte = (l2_table & ~0xFFFULL) | 0x1ULL;  // valid non-leaf

        cpu.LoadRawProgram({
            EncRrI12(0x0A, 12, 0, 1024),     // addi.w r12, r0, 1024
            EncRrr(0x81, 12, 12, 20),        // slli.w r12, r12, 20
            EncRrOff16(0x13, 0, 12, 0),      // jirl r0, r12, 0
            EncRrI12(0x0A, 8, 0, 99),        // canary if jump fails
            0x002A0000,                      // break
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 5, 0, marker),    // trap handler marker
            EncOff26(0x14, 0),               // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteMem32(l2_pte_addr, 0U);
        cpu.WriteMem32(l2_pte_addr + 4, 0U);
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);      // PLV=3 (user)
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(pipeline_mode, 128);

        const bool case_ok = cpu.ReadReg(5) == marker &&
                             cpu.ReadReg(8) == 0 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0x3FULL);
        mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
        return case_ok;
    };

    bool ok = true;
    ok = ok && run_case("mmu_fetch_tlbr_single", false, 21ULL);
    ok = ok && run_case("mmu_fetch_tlbr_pipeline", true, 22ULL);
    return ok;
}

bool RunSelfTestMmuFetchTwoLevelPermission() {
    auto run_case = [&](const char* label,
                        bool pipeline_mode,
                        std::uint64_t l2_pte_flags,
                        std::uint32_t expected_ecode,
                        std::uint64_t marker) {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t l2_table = base + 0x4000;
        const std::uint64_t ppage = base + 0x12000;
        const std::uint64_t vaddr = 0x40000000ULL;
        const std::uint64_t vpn = vaddr >> 12;
        const std::uint64_t l1_index = (vpn >> 9) & 0x1FFULL;
        const std::uint64_t l2_index = vpn & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l2_pte_addr = l2_table + (l2_index * 8ULL);
        const std::uint64_t l1_pte = (l2_table & ~0xFFFULL) | 0x1ULL;
        const std::uint64_t l2_pte = (ppage & ~0xFFFULL) | l2_pte_flags;

        cpu.LoadRawProgram({
            EncRrI12(0x0A, 12, 0, 1024),     // addi.w r12, r0, 1024
            EncRrr(0x81, 12, 12, 20),        // slli.w r12, r12, 20
            EncRrOff16(0x13, 0, 12, 0),      // jirl r0, r12, 0
            EncRrI12(0x0A, 8, 0, 99),        // canary if jump fails
            0x002A0000,                      // break if fetch permission is bypassed
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 5, 0, marker),    // trap handler marker
            EncOff26(0x14, 0),               // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteMem32(l2_pte_addr, static_cast<std::uint32_t>(l2_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l2_pte_addr + 4, static_cast<std::uint32_t>(l2_pte >> 32));
        cpu.WriteMem32(ppage, 0x002A0000U);
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);      // PLV=3 (user)
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(pipeline_mode, 128);

        const bool case_ok = cpu.ReadReg(5) == marker &&
                             cpu.ReadReg(8) == 0 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == expected_ecode);
        mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
        return case_ok;
    };

    bool ok = true;
    ok = ok && run_case("mmu_fetch_two_level_pif_single", false, 0x13ULL, 3, 23ULL);
    ok = ok && run_case("mmu_fetch_two_level_ppi_pipeline", true, 0x0FULL, 7, 24ULL);
    return ok;
}

bool RunSelfTestMmuTwoLevelDataPermission() {
    auto run_case = [&](const char* label,
                        bool pipeline_mode,
                        std::uint32_t inst,
                        std::uint64_t l2_pte_flags,
                        std::uint32_t expected_ecode,
                        std::uint64_t marker,
                        std::uint64_t initial_value,
                        bool check_memory_unchanged) {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t l2_table = base + 0x4000;
        const std::uint64_t ppage = base + 0x14000;
        const std::uint64_t vaddr = 0x40000000ULL;
        const std::uint64_t vpn = vaddr >> 12;
        const std::uint64_t l1_index = (vpn >> 9) & 0x1FFULL;
        const std::uint64_t l2_index = vpn & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l2_pte_addr = l2_table + (l2_index * 8ULL);
        const std::uint64_t l1_pte = (l2_table & ~0xFFFULL) | 0x1ULL;
        const std::uint64_t l2_pte = (ppage & ~0xFFFULL) | l2_pte_flags;

        cpu.LoadRawProgram({
            EncRrI12(0x0A, 2, 0, 0x123),   // data source / canary
            inst,
            EncRrI12(0x0A, 3, 0, 99),      // should be flushed on exception
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 5, 0, marker), // trap handler marker
            EncOff26(0x14, 0),             // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteMem32(l2_pte_addr, static_cast<std::uint32_t>(l2_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l2_pte_addr + 4, static_cast<std::uint32_t>(l2_pte >> 32));
        cpu.WriteMem32(ppage, static_cast<std::uint32_t>(initial_value));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);      // PLV=3 (user)
        cpu.WriteCsr(kCsrEentry, base + 7 * 4);
        cpu.WriteReg(1, vaddr);
        cpu.Run(pipeline_mode, 128);

        const bool value_ok = check_memory_unchanged ? (cpu.ReadMem32(ppage) == static_cast<std::uint32_t>(initial_value))
                                                     : true;
        const bool case_ok = cpu.ReadReg(5) == marker &&
                             cpu.ReadReg(3) == 0 &&
                             cpu.ReadReg(2) == 0x123ULL &&
                             value_ok &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == expected_ecode);
        mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
        return case_ok;
    };

    bool ok = true;
    ok = ok && run_case("mmu_two_level_pis_single", false, EncRrI12(0xA6, 2, 1, 0), 0x13ULL, 2, 25ULL, 0U, true);
    ok = ok && run_case("mmu_two_level_ppi_pipeline", true, EncRrI12(0xA2, 2, 1, 0), 0x0FULL, 7, 26ULL, 0x55667788U, true);
    ok = ok && run_case("mmu_two_level_pil_single", false, EncRrI12(0xA2, 2, 1, 0), 0x15ULL, 1, 27ULL, 0xAABBCCDDU, true);
    ok = ok && run_case("mmu_two_level_pil_pipeline", true, EncRrI12(0xA2, 2, 1, 0), 0x15ULL, 1, 28ULL, 0x11223344U, true);

    {
        auto run_positive_case = [&](const char* label, bool pipeline_mode) {
            mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
            cpu.Configure(false, false);
            const auto base = cpu.ram_base();
            const std::uint64_t pgdl = base + 0x3000;
            const std::uint64_t l2_table = base + 0x4000;
            const std::uint64_t ppage = base + 0x16000;
            const std::uint64_t vaddr = 0x5C000000ULL;
            const std::uint64_t vpn = vaddr >> 12;
            const std::uint64_t l1_index = (vpn >> 9) & 0x1FFULL;
            const std::uint64_t l2_index = vpn & 0x1FFULL;
            const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
            const std::uint64_t l2_pte_addr = l2_table + (l2_index * 8ULL);
            const std::uint64_t l1_pte = (l2_table & ~0xFFFULL) | 0x1ULL;
            const std::uint64_t l2_pte = (ppage & ~0xFFFULL) | 0x17ULL;  // V|R|W|USER

            cpu.LoadRawProgram({
                EncRrI12(0xA6, 2, 1, 0),      // st.w r2, r1, 0
                0x03400000,
                0x03400000,
                0x03400000,
                EncRrI12(0xA2, 3, 1, 0),      // ld.w r3, r1, 0
                EncRrI12(0x0A, 4, 0, 7),      // marker after store
                0x03400000,
                0x03400000,
                0x03400000,
                0x002A0000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
            }, base);
            cpu.Reset();
            cpu.WriteReg(1, vaddr);
            cpu.WriteReg(2, 0x357ULL);
            cpu.WriteMem32(ppage, 0U);
            cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
            cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
            cpu.WriteMem32(l2_pte_addr, static_cast<std::uint32_t>(l2_pte & 0xFFFFFFFFULL));
            cpu.WriteMem32(l2_pte_addr + 4, static_cast<std::uint32_t>(l2_pte >> 32));
            cpu.WriteCsr(kCsrPgdl, pgdl);
            cpu.WriteCsr(kCsrCrmd, 0x3ULL);  // PLV=3 (user)
            cpu.Run(pipeline_mode, 128);

            const bool case_ok = cpu.ReadReg(2) == 0x357ULL &&
                                 cpu.ReadReg(3) == 0x357ULL &&
                                 cpu.ReadReg(4) == 7 &&
                                 cpu.ReadMem32(ppage) == 0x357U &&
                                 ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0);
            ok = ok && case_ok;
            mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
            return case_ok;
        };

        ok = ok && run_positive_case("mmu_two_level_user_page_store_single", false);
        ok = ok && run_positive_case("mmu_two_level_user_page_store_pipeline", true);
    }

    {
        auto run_positive_load_case = [&](const char* label, bool pipeline_mode) {
            mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
            cpu.Configure(false, false);
            const auto base = cpu.ram_base();
            const std::uint64_t pgdl = base + 0x3000;
            const std::uint64_t l2_table = base + 0x4000;
            const std::uint64_t ppage = base + 0x17000;
            const std::uint64_t vaddr = 0x5D000000ULL;
            const std::uint64_t vpn = vaddr >> 12;
            const std::uint64_t l1_index = (vpn >> 9) & 0x1FFULL;
            const std::uint64_t l2_index = vpn & 0x1FFULL;
            const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
            const std::uint64_t l2_pte_addr = l2_table + (l2_index * 8ULL);
            const std::uint64_t l1_pte = (l2_table & ~0xFFFULL) | 0x1ULL;
            const std::uint64_t l2_pte = (ppage & ~0xFFFULL) | 0x13ULL;  // V|R|USER

            cpu.LoadRawProgram({
                EncRrI12(0xA2, 2, 1, 0),      // ld.w r2, r1, 0
                EncRrr(0x20, 3, 2, 2),        // add.w r3, r2, r2
                EncRrI12(0x0A, 4, 0, 7),      // marker after load
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                EncOff26(0x14, 0),            // loop forever
            }, base);
            cpu.Reset();
            cpu.WriteReg(1, vaddr);
            cpu.WriteMem32(ppage, 0x12345678U);
            cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
            cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
            cpu.WriteMem32(l2_pte_addr, static_cast<std::uint32_t>(l2_pte & 0xFFFFFFFFULL));
            cpu.WriteMem32(l2_pte_addr + 4, static_cast<std::uint32_t>(l2_pte >> 32));
            cpu.WriteCsr(kCsrPgdl, pgdl);
            cpu.WriteCsr(kCsrCrmd, 0x3ULL);  // PLV=3 (user)
            cpu.Run(pipeline_mode, 128);

            const bool case_ok = cpu.ReadReg(2) == 0x12345678ULL &&
                                 cpu.ReadReg(3) == 0x2468ACF0ULL &&
                                 cpu.ReadReg(4) == 7 &&
                                 cpu.ReadMem32(ppage) == 0x12345678U &&
                                 ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0);
            ok = ok && case_ok;
            mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
            return case_ok;
        };

        ok = ok && run_positive_load_case("mmu_two_level_user_page_load_single", false);
        ok = ok && run_positive_load_case("mmu_two_level_user_page_load_pipeline", true);
    }
    return ok;
}

bool RunSelfTestMmuTwoLevelInvalidLeafTlbr() {
    auto run_case = [&](const char* label,
                        bool pipeline_mode,
                        std::uint32_t inst,
                        std::uint64_t marker,
                        std::uint32_t initial_value) {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t l2_table = base + 0x4000;
        const std::uint64_t ppage = base + 0x15000;
        const std::uint64_t vaddr = 0x40000000ULL;
        const std::uint64_t vpn = vaddr >> 12;
        const std::uint64_t l1_index = (vpn >> 9) & 0x1FFULL;
        const std::uint64_t l2_index = vpn & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l2_pte_addr = l2_table + (l2_index * 8ULL);
        const std::uint64_t l1_pte = (l2_table & ~0xFFFULL) | 0x1ULL;

        cpu.LoadRawProgram({
            EncRrI12(0x0A, 2, 0, 0x123),   // canary register value
            inst,
            EncRrI12(0x0A, 3, 0, 99),      // should be flushed on TLBR
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 5, 0, marker),  // trap handler marker
            EncOff26(0x14, 0),             // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteMem32(l2_pte_addr, 0U);
        cpu.WriteMem32(l2_pte_addr + 4, 0U);
        cpu.WriteMem32(ppage, initial_value);
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);      // PLV=3 (user)
        cpu.WriteCsr(kCsrEentry, base + 7 * 4);
        cpu.WriteReg(1, vaddr);
        cpu.Run(pipeline_mode, 128);

        const bool case_ok = cpu.ReadReg(5) == marker &&
                             cpu.ReadReg(2) == 0x123ULL &&
                             cpu.ReadReg(3) == 0 &&
                             cpu.ReadMem32(ppage) == initial_value &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0x3FULL);
        mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
        return case_ok;
    };

    bool ok = true;
    ok = ok && run_case("mmu_two_level_invalid_leaf_tlbr_single", false, EncRrI12(0xA2, 2, 1, 0), 29ULL, 0x11223344U);
    ok = ok && run_case("mmu_two_level_invalid_leaf_tlbr_pipeline", true, EncRrI12(0xA6, 2, 1, 0), 30ULL, 0x55667788U);
    return ok;
}

bool RunSelfTestMmuAleOverTlbrPriority() {
    auto run_case = [&](const char* label, bool pipeline_mode, bool is_store, std::uint64_t marker) {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t vaddr = 0x1001ULL;

        cpu.LoadRawProgram({
            EncRrI12(0x0A, 2, 0, 0x55),      // store data canary
            is_store ? EncRrI12(0xA6, 2, 1, 0) : EncRrI12(0xA2, 3, 1, 0),
            EncRrI12(0x0A, 4, 0, 99),        // should be flushed on ALE
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 5, 0, marker),    // trap handler marker
            EncOff26(0x14, 0),               // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteCsr(kCsrEentry, base + 6 * 4);
        cpu.Run(pipeline_mode, 128);

        const bool reg_ok = is_store ? (cpu.ReadReg(2) == 0x55ULL) : (cpu.ReadReg(3) == 0);
        const bool case_ok = cpu.ReadReg(5) == marker && reg_ok &&
                             cpu.ReadCsr(kCsrBadv) == vaddr &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 9);
        mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
        return case_ok;
    };

    bool ok = true;
    ok = ok && run_case("mmu_ale_over_tlbr_load_single", false, false, 33ULL);
    ok = ok && run_case("mmu_ale_over_tlbr_load_pipeline", true, false, 34ULL);
    ok = ok && run_case("mmu_ale_over_tlbr_store_single", false, true, 35ULL);
    ok = ok && run_case("mmu_ale_over_tlbr_store_pipeline", true, true, 36ULL);
    return ok;
}

bool RunSelfTestExceptionPriorityMatrix() {
    bool ok = true;
    ok = ok && RunSelfTestTrapPriorityOverBranchPipeline();
    ok = ok && RunSelfTestSyscallOverIllegalPriority();
    ok = ok && RunSelfTestMmuAleOverTlbrPriority();
    ok = ok && RunSelfTestMmuTwoLevelInvalidLeafTlbr();
    ok = ok && RunSelfTestAdefFromErtn();
    mycpu::LogInfo(std::string("[selftest] exception_priority_matrix: ") + (ok ? "PASS" : "FAIL"));
    return ok;
}

bool RunSelfTestDiffTestLegacyCompat() {
    std::error_code ec;
    std::filesystem::create_directories("tests/tmp", ec);
    const std::string ext_path = "tests/tmp/difftest_ext.csv";
    const std::string legacy_path = "tests/tmp/difftest_legacy.csv";

    mycpu::Cpu cpu_dump(256ULL * 1024ULL * 1024ULL);
    cpu_dump.Configure(false, false);
    const auto base = cpu_dump.ram_base();
    cpu_dump.LoadRawProgram({
        EncRrI12(0x0A, 1, 0, 3),          // addi.w r1, r0, 3
        EncRrI12(0x0A, 2, 1, 4),          // addi.w r2, r1, 4
        EncRrr(0x20, 3, 1, 2),            // add.w r3, r1, r2
        0x002A0000,
    }, base);

    std::string err;
    bool case_ok = cpu_dump.EnableDiffTestDump(ext_path, &err);
    if (case_ok) {
        cpu_dump.Reset();
        cpu_dump.Run(false, 64);
        case_ok = cpu_dump.FinalizeDiffTest(&err);
    }

    if (case_ok) {
        std::ifstream in(ext_path);
        std::ofstream out(legacy_path, std::ios::out | std::ios::trunc);
        if (!in || !out) {
            case_ok = false;
        } else {
            std::string line;
            while (std::getline(in, line)) {
                out << TrimDiffLineToLegacyPcGpr(line) << '\n';
            }
        }
    }

    mycpu::Cpu cpu_cmp(256ULL * 1024ULL * 1024ULL);
    cpu_cmp.Configure(false, false);
    cpu_cmp.LoadRawProgram({
        EncRrI12(0x0A, 1, 0, 3),
        EncRrI12(0x0A, 2, 1, 4),
        EncRrr(0x20, 3, 1, 2),
        0x002A0000,
    }, base);
    if (case_ok) {
        case_ok = cpu_cmp.EnableDiffTestCompare(legacy_path, &err);
    }
    if (case_ok) {
        cpu_cmp.Reset();
        cpu_cmp.Run(false, 64);
        case_ok = cpu_cmp.FinalizeDiffTest(&err);
    }

    mycpu::LogInfo(std::string("[selftest] difftest_legacy_compat: ") + (case_ok ? "PASS" : "FAIL"));
    return case_ok;
}

bool RunSelfTestDiffTestKeyValueCompat() {
    std::error_code ec;
    std::filesystem::create_directories("tests/tmp", ec);
    const std::string ext_path = "tests/tmp/difftest_ext_kv.csv";
    const std::string kv_path = "tests/tmp/difftest_qemu_style.kv";

    mycpu::Cpu cpu_dump(256ULL * 1024ULL * 1024ULL);
    cpu_dump.Configure(false, false);
    const auto base = cpu_dump.ram_base();
    cpu_dump.LoadRawProgram({
        EncRrI12(0x0A, 1, 0, 5),
        EncRrI12(0x0A, 2, 1, 8),
        EncRrr(0x20, 3, 1, 2),
        0x002A0000,
    }, base);

    std::string err;
    bool case_ok = cpu_dump.EnableDiffTestDump(ext_path, &err);
    if (case_ok) {
        cpu_dump.Reset();
        cpu_dump.Run(false, 64);
        case_ok = cpu_dump.FinalizeDiffTest(&err);
    }

    if (case_ok) {
        std::ifstream in(ext_path);
        std::ofstream out(kv_path, std::ios::out | std::ios::trunc);
        if (!in || !out) {
            case_ok = false;
        } else {
            std::string line;
            while (std::getline(in, line)) {
                const std::string kv = BuildKeyValueLineFromExtCsv(line);
                if (kv.empty()) {
                    case_ok = false;
                    break;
                }
                out << kv << '\n';
            }
        }
    }

    mycpu::Cpu cpu_cmp(256ULL * 1024ULL * 1024ULL);
    cpu_cmp.Configure(false, false);
    cpu_cmp.LoadRawProgram({
        EncRrI12(0x0A, 1, 0, 5),
        EncRrI12(0x0A, 2, 1, 8),
        EncRrr(0x20, 3, 1, 2),
        0x002A0000,
    }, base);
    if (case_ok) {
        case_ok = cpu_cmp.EnableDiffTestCompare(kv_path, &err);
    }
    if (case_ok) {
        cpu_cmp.Reset();
        cpu_cmp.Run(false, 64);
        case_ok = cpu_cmp.FinalizeDiffTest(&err);
    }

    mycpu::LogInfo(std::string("[selftest] difftest_keyvalue_compat: ") + (case_ok ? "PASS" : "FAIL"));
    return case_ok;
}

bool RunSelfTestDiffTestKeyValuePartialCompat() {
    std::error_code ec;
    std::filesystem::create_directories("tests/tmp", ec);
    const std::string ext_path = "tests/tmp/difftest_ext_kv_partial.csv";
    const std::string kv_path = "tests/tmp/difftest_qemu_style_partial.kv";

    mycpu::Cpu cpu_dump(256ULL * 1024ULL * 1024ULL);
    cpu_dump.Configure(false, false);
    const auto base = cpu_dump.ram_base();
    cpu_dump.LoadRawProgram({
        EncRrI12(0x0A, 1, 0, 9),
        EncRrI12(0x0A, 2, 1, 6),
        EncRrr(0x20, 3, 1, 2),
        0x002A0000,
    }, base);

    std::string err;
    bool case_ok = cpu_dump.EnableDiffTestDump(ext_path, &err);
    if (case_ok) {
        cpu_dump.Reset();
        cpu_dump.Run(false, 64);
        case_ok = cpu_dump.FinalizeDiffTest(&err);
    }

    if (case_ok) {
        std::ifstream in(ext_path);
        std::ofstream out(kv_path, std::ios::out | std::ios::trunc);
        if (!in || !out) {
            case_ok = false;
        } else {
            static constexpr std::array<bool, 8> kCsrMask = {
                true, false, true, false, false, true, false, false
            };
            std::string line;
            while (std::getline(in, line)) {
                const std::string kv = BuildKeyValueLineFromExtCsv(line, &kCsrMask);
                if (kv.empty()) {
                    case_ok = false;
                    break;
                }
                out << kv << '\n';
            }
        }
    }

    mycpu::Cpu cpu_cmp(256ULL * 1024ULL * 1024ULL);
    cpu_cmp.Configure(false, false);
    cpu_cmp.LoadRawProgram({
        EncRrI12(0x0A, 1, 0, 9),
        EncRrI12(0x0A, 2, 1, 6),
        EncRrr(0x20, 3, 1, 2),
        0x002A0000,
    }, base);
    if (case_ok) {
        case_ok = cpu_cmp.EnableDiffTestCompare(kv_path, &err);
    }
    if (case_ok) {
        cpu_cmp.Reset();
        cpu_cmp.Run(false, 64);
        case_ok = cpu_cmp.FinalizeDiffTest(&err);
    }

    mycpu::LogInfo(std::string("[selftest] difftest_keyvalue_partial_compat: ") + (case_ok ? "PASS" : "FAIL"));
    return case_ok;
}

bool RunSelfTests() {
    bool ok = true;

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 1, 0, 5),          // addi.w r1, r0, 5
            EncRrI12(0x0A, 2, 0, 7),          // addi.w r2, r0, 7
            EncRrr(0x20, 3, 1, 2),            // add.w r3, r1, r2
            EncRrr(0x22, 4, 3, 1),            // sub.w r4, r3, r1
            EncRrI12(0x0D, 5, 4, 3),          // andi r5, r4, 3
            EncRrI12(0x0E, 6, 5, 8),          // ori r6, r5, 8
            EncRrr(0x2B, 7, 6, 1),            // xor r7, r6, r1
            0x002A0000,                       // break
        }, base);
        cpu.Reset();
        cpu.Run(false, 64);

        const bool case_ok = cpu.ReadReg(3) == 12 && cpu.ReadReg(4) == 7 &&
                             cpu.ReadReg(5) == 3 && cpu.ReadReg(6) == 11 &&
                             cpu.ReadReg(7) == 14;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] alu_logic: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const auto data_addr = base + 0x100;
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 2, 0, 42),         // addi.w r2, r0, 42
            EncRrI12(0xA6, 2, 1, 0),          // st.w r2, r1, 0
            EncRrI12(0xA2, 3, 1, 0),          // ld.w r3, r1, 0
            EncRrOff16(0x16, 2, 3, 8),        // beq r2, r3, +8
            EncRrI12(0x0A, 4, 0, 1),          // addi.w r4, r0, 1 (skip)
            EncRrI12(0x0A, 4, 0, 2),          // addi.w r4, r0, 2
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, data_addr);
        cpu.Run(false, 64);

        const bool case_ok = cpu.ReadReg(3) == 42 && cpu.ReadReg(4) == 2 &&
                             cpu.ReadMem32(data_addr) == 42;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] mem_branch: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const auto target = base + 3 * 4;
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 10, 0, 1),         // addi.w r10, r0, 1
            EncRrOff16(0x13, 12, 11, 0),      // jirl r11, r12, 0
            EncRrI12(0x0A, 10, 0, 99),        // skipped
            EncRrI12(0x0A, 10, 10, 2),        // addi.w r10, r10, 2
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(12, target);
        cpu.Run(false, 64);

        const bool case_ok = cpu.ReadReg(10) == 3 && cpu.ReadReg(11) == (base + 8);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] jirl_link: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const auto data_addr = base + 0x180;
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 2, 0, -1),         // addi.w r2, r0, -1
            EncRrI12(0xA4, 2, 1, 0),          // st.b r2, r1, 0
            EncRrI12(0xA0, 3, 1, 0),          // ld.b r3, r1, 0
            EncRrI12(0xA8, 4, 1, 0),          // ld.bu r4, r1, 0
            EncRrI12(0x0A, 2, 0, -2),         // addi.w r2, r0, -2
            EncRrI12(0xA5, 2, 1, 2),          // st.h r2, r1, 2
            EncRrI12(0xA1, 5, 1, 2),          // ld.h r5, r1, 2
            EncRrI12(0xA9, 6, 1, 2),          // ld.hu r6, r1, 2
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, data_addr);
        cpu.Run(false, 64);

        const bool case_ok =
            (static_cast<std::int64_t>(cpu.ReadReg(3)) == -1) &&
            cpu.ReadReg(4) == 255 &&
            (static_cast<std::int64_t>(cpu.ReadReg(5)) == -2) &&
            cpu.ReadReg(6) == 65534;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] byte_half_mem: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 1, 0, 1),          // addi.w r1, r0, 1
            EncRrI12(0x0A, 2, 0, 2),          // addi.w r2, r0, 2
            EncRrr(0x24, 3, 1, 2),            // slt r3, r1, r2
            EncRrr(0x25, 4, 2, 1),            // sltu r4, r2, r1
            EncRrr(0x2E, 5, 2, 1),            // sll.w r5, r2, r1 (2<<1=4)
            EncRrr(0x89, 6, 5, 1),            // srli.w r6, r5, 1
            EncRrr(0x91, 7, 6, 1),            // srai.w r7, r6, 1
            EncROffs21(0x10, 4, 8),           // beqz r4, +8
            EncRrI12(0x0A, 8, 0, 9),          // skipped
            EncRrI12(0x0A, 8, 0, 3),          // executed
            EncCsrwr(0x30, 8),                // csrwr r8, SAVE0
            EncCsrrd(0x30, 9),                // csrrd r9, SAVE0
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(3) == 1 && cpu.ReadReg(4) == 0 &&
                             cpu.ReadReg(5) == 4 && cpu.ReadReg(6) == 2 &&
                             cpu.ReadReg(7) == 1 && cpu.ReadReg(8) == 0 &&
                             cpu.ReadReg(9) == 3;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] cmp_shift_csr: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 1, 0, 1),          // addi.w r1, r0, 1
            EncROffs21(0x10, 1, 8),           // beqz r1, +8 (not taken)
            EncOff26(0x14, 8),                // b +8
            EncRrI12(0x0A, 2, 0, 99),         // skipped by b
            EncRrI12(0x0A, 2, 0, 7),          // target
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(2) == 7;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] pipeline_branch_flush: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const auto data_addr = base + 0x240;
        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0
            EncRrr(0x20, 3, 2, 2),            // add.w r3, r2, r2 (load-use hazard)
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, data_addr);
        cpu.WriteMem32(data_addr, 9);
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(3) == 18;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] pipeline_load_use: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            0x002B0000,                       // syscall
            EncRrI12(0x0A, 2, 0, 1),          // must be skipped after trap
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 3, 0, 7),          // trap handler entry
            EncOff26(0x14, 0),                // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 64);

        const bool case_ok = cpu.ReadReg(2) == 0 && cpu.ReadReg(3) == 7 &&
                             cpu.ReadCsr(kCsrEra) == base &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 11);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] trap_syscall_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 1, 0, 1),          // retire one normal inst first
            0x002B0000,                       // syscall
            EncRrI12(0x0A, 2, 0, 5),          // must be flushed
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 3, 0, 11),         // trap handler entry
            EncOff26(0x14, 0),                // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(1) == 1 && cpu.ReadReg(2) == 0 && cpu.ReadReg(3) == 11;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] trap_syscall_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            0x06483800,                       // ertn
            0x002A0000,                       // break
        }, base);
        cpu.Reset();
        cpu.WriteCsr(kCsrCrmd, 0x0ULL);      // current in kernel mode
        cpu.WriteCsr(kCsrPrmd, 0x7ULL);      // previous mode: PLV=3, IE=1
        cpu.WriteCsr(kCsrEra, base + 4);
        cpu.Run(false, 16);

        const bool case_ok = (cpu.ReadCsr(kCsrCrmd) & 0x7ULL) == 0x7ULL;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] ertn_restore_prmd_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (misaligned)
            EncRrI12(0x0A, 3, 0, 1),          // must be skipped
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 15),         // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, base + 0x123ULL);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 15 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 9);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] ale_load_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 2, 0, 9),          // addi.w r2, r0, 9
            EncRrI12(0xA5, 2, 1, 0),          // st.h r2, r1, 0 (misaligned)
            EncRrI12(0x0A, 3, 0, 1),          // must be flushed
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 16),         // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, base + 0x125ULL);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 16 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 9);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] ale_store_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (unmapped vaddr)
            EncRrI12(0x0A, 3, 0, 1),          // must be skipped after trap
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 6),          // tlbr handler entry
            EncOff26(0x14, 0),                // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, 0x1000ULL);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 6 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0x3FULL);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] tlbr_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (unmapped vaddr)
            EncRrI12(0x0A, 3, 0, 1),          // must be flushed
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 5),          // tlbr handler entry
            EncOff26(0x14, 0),                // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, 0x1000ULL);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 5 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0x3FULL);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] tlbr_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x2000;
        const std::uint64_t ppage = base + 0x5000;
        const std::uint64_t vaddr = 0x40000000ULL;
        const std::uint64_t index = (vaddr >> 12) & 0x1FFULL;
        const std::uint64_t pte_addr = pgdl + (index * 8ULL);
        const std::uint64_t pte = (ppage & ~0xFFFULL) | 0x7ULL;  // V|R|W

        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 via page table
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0x12345678U);
        cpu.WriteMem32(pte_addr, static_cast<std::uint32_t>(pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(pte_addr + 4, static_cast<std::uint32_t>(pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.Run(false, 64);

        const bool case_ok = cpu.ReadReg(2) == 0x12345678ULL &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] page_walk_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x2000;
        const std::uint64_t l2_table = base + 0x4000;
        const std::uint64_t ppage = base + 0x8000;
        const std::uint64_t vaddr = 0x41234000ULL;
        const std::uint64_t vpn = vaddr >> 12;
        const std::uint64_t l1_index = (vpn >> 9) & 0x1FFULL;
        const std::uint64_t l2_index = vpn & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l2_pte_addr = l2_table + (l2_index * 8ULL);
        const std::uint64_t l1_pte = (l2_table & ~0xFFFULL) | 0x1ULL; // non-leaf valid
        const std::uint64_t l2_pte = (ppage & ~0xFFFULL) | 0x7ULL;    // V|R|W

        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 via 2-level page table
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0x2468ACE0U);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteMem32(l2_pte_addr, static_cast<std::uint32_t>(l2_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l2_pte_addr + 4, static_cast<std::uint32_t>(l2_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.Run(false, 64);

        const bool case_ok = cpu.ReadReg(2) == 0x2468ACE0ULL &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] page_walk_two_level_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0x9000;
        const std::uint64_t vaddr = 0x50000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0x3ULL;    // V|R, no W

        cpu.LoadRawProgram({
            EncRrI12(0x0A, 2, 0, 9),          // addi.w r2, r0, 9
            EncRrI12(0xA6, 2, 1, 0),          // st.w r2, r1, 0 (should trigger PIS)
            EncRrI12(0x0A, 3, 0, 1),          // must be skipped
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 8),          // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 8 &&
                             cpu.ReadMem32(ppage) == 0 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 2);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_pis_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0xA000;
        const std::uint64_t vaddr = 0x52000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0x5ULL;    // V|W, no R

        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (should trigger PIL)
            EncRrI12(0x0A, 3, 0, 1),          // must be skipped
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 7),          // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0x11111111U);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 7 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 1);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_pil_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0xB000;
        const std::uint64_t vaddr = 0x53000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0x5ULL;    // V|W, no R

        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (should trigger PIL)
            EncRrI12(0x0A, 3, 0, 1),          // must be flushed
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 6),          // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0x22222222U);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 6 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 1);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_pil_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0xC000;
        const std::uint64_t vaddr = 0x54000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0x7ULL;    // V|R|W, no X

        cpu.LoadRawProgram({
            EncRrOff16(0x13, 12, 0, 0),       // jirl r0, r12, 0
            EncRrI12(0x0A, 5, 0, 1),          // must be skipped after PIF
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 6, 0, 9),          // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(12, vaddr);
        cpu.WriteMem32(ppage, EncRrI12(0x0A, 7, 0, 3));
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(5) == 0 && cpu.ReadReg(6) == 9 && cpu.ReadReg(7) == 0 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 3);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_pif_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0xD000;
        const std::uint64_t vaddr = 0x55000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0x7ULL;    // V|R|W, no X

        cpu.LoadRawProgram({
            EncRrOff16(0x13, 12, 0, 0),       // jirl r0, r12, 0
            EncRrI12(0x0A, 5, 0, 1),          // must be flushed
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 6, 0, 10),         // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(12, vaddr);
        cpu.WriteMem32(ppage, EncRrI12(0x0A, 7, 0, 3));
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(5) == 0 && cpu.ReadReg(6) == 10 && cpu.ReadReg(7) == 0 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 3);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_pif_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0xE000;
        const std::uint64_t vaddr = 0x56000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0xFULL;    // V|R|W|X, no USER

        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (user mode should trigger PPI)
            EncRrI12(0x0A, 3, 0, 1),          // must be skipped
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 12),         // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0x33333333U);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);       // PLV=3 (user)
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 12 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 7);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_ppi_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0xE000;
        const std::uint64_t vaddr = 0x57000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0xFULL;    // V|R|W|X, no USER

        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (user mode should trigger PPI)
            EncRrI12(0x0A, 3, 0, 1),          // must be flushed
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 13),         // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0x44444444U);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);       // PLV=3 (user)
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 13 &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 7);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_ppi_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0x10000;
        const std::uint64_t vaddr = 0x59000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0xFULL;    // V|R|W|X, no USER

        cpu.LoadRawProgram({
            EncRrI12(0x0A, 2, 0, 9),          // addi.w r2, r0, 9
            EncRrI12(0xA6, 2, 1, 0),          // st.w r2, r1, 0 (user mode should trigger PPI)
            EncRrI12(0x0A, 3, 0, 1),          // must be skipped
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 4, 0, 14),         // trap handler entry
            EncOff26(0x14, 0),
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0U);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);       // PLV=3 (user)
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(3) == 0 && cpu.ReadReg(4) == 14 &&
                             cpu.ReadMem32(ppage) == 0U &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 7);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_ppi_store_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0xF000;
        const std::uint64_t vaddr = 0x58000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0x13ULL;   // V|R|USER

        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (user mode should pass)
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 0x55667788U);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);       // PLV=3 (user)
        cpu.Run(false, 64);

        const bool case_ok = cpu.ReadReg(2) == 0x55667788ULL &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_user_page_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        const std::uint64_t pgdl = base + 0x3000;
        const std::uint64_t ppage = base + 0x11000;
        const std::uint64_t vaddr = 0x5A000000ULL;
        const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
        const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
        const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0x13ULL;   // V|R|USER

        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0
            EncRrr(0x20, 3, 2, 2),            // add.w r3, r2, r2
            0x002A0000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, vaddr);
        cpu.WriteMem32(ppage, 11U);
        cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
        cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
        cpu.WriteCsr(kCsrPgdl, pgdl);
        cpu.WriteCsr(kCsrCrmd, 0x3ULL);       // PLV=3 (user)
        cpu.Run(true, 128);

        const bool case_ok = cpu.ReadReg(2) == 11ULL && cpu.ReadReg(3) == 22ULL &&
                             ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] permission_user_page_pipeline: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        auto run_case = [&](const char* label, bool pipeline_mode) {
            mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
            cpu.Configure(false, false);
            const auto base = cpu.ram_base();
            const std::uint64_t pgdl = base + 0x3000;
            const std::uint64_t ppage = base + 0x12000;
            const std::uint64_t vaddr = 0x5B000000ULL;
            const std::uint64_t l1_index = ((vaddr >> 12) >> 9) & 0x1FFULL;
            const std::uint64_t l1_pte_addr = pgdl + (l1_index * 8ULL);
            const std::uint64_t l1_pte = (ppage & ~0xFFFULL) | 0x17ULL;   // V|R|W|USER

            cpu.LoadRawProgram({
                EncRrI12(0xA6, 2, 1, 0),         // st.w r2, r1, 0
                0x03400000,
                0x03400000,
                0x03400000,
                EncRrI12(0xA2, 3, 1, 0),         // ld.w r3, r1, 0
                EncRrI12(0x0A, 4, 0, 7),         // marker after store
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x002A0000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
                0x03400000,
            }, base);
            cpu.Reset();
            cpu.WriteReg(1, vaddr);
            cpu.WriteReg(2, 0x246ULL);
            cpu.WriteMem32(ppage, 0U);
            cpu.WriteMem32(l1_pte_addr, static_cast<std::uint32_t>(l1_pte & 0xFFFFFFFFULL));
            cpu.WriteMem32(l1_pte_addr + 4, static_cast<std::uint32_t>(l1_pte >> 32));
            cpu.WriteCsr(kCsrPgdl, pgdl);
            cpu.WriteCsr(kCsrCrmd, 0x3ULL);      // PLV=3 (user)
            cpu.Run(pipeline_mode, 128);

            const bool case_ok = cpu.ReadReg(2) == 0x246ULL &&
                                 cpu.ReadReg(3) == 0x246ULL &&
                                 cpu.ReadReg(4) == 7 &&
                                 cpu.ReadMem32(ppage) == 0x246U &&
                                 ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 0);
            ok = ok && case_ok;
            if (!case_ok) {
                std::ostringstream oss;
                oss << "[selftest] " << label
                    << " debug: r4=0x" << std::hex << cpu.ReadReg(4)
                    << " mem=0x" << cpu.ReadMem32(ppage)
                    << " estat=0x" << cpu.ReadCsr(kCsrEstat)
                    << " pc=0x" << cpu.ReadCsr(kCsrEra);
                mycpu::LogInfo(oss.str());
            }
            mycpu::LogInfo(std::string("[selftest] ") + label + ": " + (case_ok ? "PASS" : "FAIL"));
            return case_ok;
        };

        ok = ok && run_case("permission_user_page_store_single", false);
        ok = ok && run_case("permission_user_page_store_pipeline", true);
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0x0A, 6, 6, 1),          // heartbeat loop body
            EncOff26(0x14, -4),               // loop
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 7, 0, 9),          // interrupt handler
            EncOff26(0x14, 0),                // loop forever
        }, base);
        cpu.Reset();
        cpu.WriteCsr(kCsrEentry, base + 16 * 4);
        cpu.WriteCsr(kCsrCrmd, 1ULL << 2);    // CRMD.IE
        cpu.WriteCsr(kCsrEcfg, 1ULL << 11);   // ECFG.LIE[11]
        cpu.WriteCsr(kCsrTcfg, (6ULL << 2) | 0x1ULL);  // one-shot timer, init=6
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(7) == 9 && ((cpu.ReadCsr(kCsrEstat) & (1ULL << 11)) != 0);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[selftest] timer_interrupt_single: ") + (case_ok ? "PASS" : "FAIL"));
    }

    ok = ok && RunSelfTestTimerInterruptGated();
    ok = ok && RunSelfTestErtnRestorePrmdPipeline();
    ok = ok && RunSelfTestCompareBranchLinkEdgePipeline();
    ok = ok && RunSelfTestCsrxchgPipeline();
    ok = ok && RunSelfTestMmuFetchPermissionPipeline();
    ok = ok && RunSelfTestMmuFetchTlbr();
    ok = ok && RunSelfTestMmuFetchTwoLevelPermission();
    ok = ok && RunSelfTestMmuTwoLevelDataPermission();
    ok = ok && RunSelfTestExceptionPriorityMatrix();
    ok = ok && RunSelfTestDiffTestLegacyCompat();
    ok = ok && RunSelfTestDiffTestKeyValueCompat();
    ok = ok && RunSelfTestDiffTestKeyValuePartialCompat();
    return ok;
}

bool RunFullDemo() {
    bool ok = true;

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, true);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrr(0x20, 3, 1, 2),            // add.w r3, r1, r2
            0x03400000,                       // nop
            0x03400000,                       // nop
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, 5);
        cpu.WriteReg(2, 8);
        cpu.Run(true, 64);

        const bool case_ok = cpu.ReadReg(3) == 13;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[demo] pipeline_arithmetic: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0xA4, 2, 1, 0),          // st.b r2, r1, 0
            EncRrI12(0xA4, 3, 1, 0),          // st.b r3, r1, 0
            EncRrI12(0xA4, 4, 1, 0),          // st.b r4, r1, 0
            EncRrI12(0x0A, 5, 0, 1),          // addi.w r5, r0, 1
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, mycpu::Memory::kUartData);
        cpu.WriteReg(2, static_cast<std::uint64_t>('O'));
        cpu.WriteReg(3, static_cast<std::uint64_t>('K'));
        cpu.WriteReg(4, static_cast<std::uint64_t>('\n'));
        cpu.Run(false, 64);

        const bool case_ok = cpu.ReadReg(5) == 1;
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[demo] uart_mmio_output: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        mycpu::Cpu cpu(256ULL * 1024ULL * 1024ULL);
        cpu.Configure(false, false);
        const auto base = cpu.ram_base();
        cpu.LoadRawProgram({
            EncRrI12(0xA2, 2, 1, 0),          // ld.w r2, r1, 0 (misaligned -> ALE)
            EncRrI12(0x0A, 6, 0, 1),          // must be skipped
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            0x03400000,
            EncRrI12(0x0A, 6, 0, 7),          // trap handler entry
            0x002A0000,
        }, base);
        cpu.Reset();
        cpu.WriteReg(1, base + 0x123ULL);
        cpu.WriteCsr(kCsrEentry, base + 8 * 4);
        cpu.Run(false, 128);

        const bool case_ok = cpu.ReadReg(6) == 7 && ((cpu.ReadCsr(kCsrEstat) & 0x3FULL) == 9);
        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[demo] exception_ale_trap: ") + (case_ok ? "PASS" : "FAIL"));
    }

    {
        std::error_code ec;
        std::filesystem::create_directories("tests/expected", ec);
        const std::string ref_path = "tests/expected/demo_ref.csv";

        mycpu::Cpu cpu_dump(256ULL * 1024ULL * 1024ULL);
        cpu_dump.Configure(false, false);
        const auto base = cpu_dump.ram_base();
        cpu_dump.LoadRawProgram({
            EncRrI12(0x0A, 1, 0, 3),          // addi.w r1, r0, 3
            EncRrI12(0x0A, 2, 1, 4),          // addi.w r2, r1, 4
            EncRrr(0x20, 3, 1, 2),            // add.w r3, r1, r2
            0x002A0000,
        }, base);

        std::string err;
        bool case_ok = cpu_dump.EnableDiffTestDump(ref_path, &err);
        if (case_ok) {
            cpu_dump.Reset();
            cpu_dump.Run(false, 64);
            case_ok = cpu_dump.FinalizeDiffTest(&err);
        }

        mycpu::Cpu cpu_cmp(256ULL * 1024ULL * 1024ULL);
        cpu_cmp.Configure(false, false);
        cpu_cmp.LoadRawProgram({
            EncRrI12(0x0A, 1, 0, 3),
            EncRrI12(0x0A, 2, 1, 4),
            EncRrr(0x20, 3, 1, 2),
            0x002A0000,
        }, base);
        if (case_ok) {
            case_ok = cpu_cmp.EnableDiffTestCompare(ref_path, &err);
        }
        if (case_ok) {
            cpu_cmp.Reset();
            cpu_cmp.Run(false, 64);
            case_ok = cpu_cmp.FinalizeDiffTest(&err);
        }

        ok = ok && case_ok;
        mycpu::LogInfo(std::string("[demo] difftest_roundtrip: ") + (case_ok ? "PASS" : "FAIL"));
        if (!case_ok) {
            mycpu::LogError("[demo] difftest detail: " + err);
        }
    }

    return ok;
}

struct GamePos {
    int row = 0;
    int col = 0;
};

bool SameGamePos(const GamePos& lhs, const GamePos& rhs) {
    return lhs.row == rhs.row && lhs.col == rhs.col;
}

bool IsInsideBoard(const std::vector<std::string>& map, const GamePos& pos) {
    return pos.row >= 0 && pos.row < static_cast<int>(map.size()) &&
           pos.col >= 0 && pos.col < static_cast<int>(map[static_cast<std::size_t>(pos.row)].size());
}

int FindFoodIndex(const std::vector<GamePos>& foods, const GamePos& pos) {
    for (int i = 0; i < static_cast<int>(foods.size()); ++i) {
        if (SameGamePos(foods[static_cast<std::size_t>(i)], pos)) {
            return i;
        }
    }
    return -1;
}

void RemoveFoodAt(std::vector<GamePos>* foods, const GamePos& pos) {
    if (foods == nullptr) {
        return;
    }
    foods->erase(std::remove_if(foods->begin(), foods->end(), [&](const GamePos& food) {
        return SameGamePos(food, pos);
    }), foods->end());
}

void DrawTerminalGameBoard(const std::vector<std::string>& map, const std::deque<GamePos>& snake, const std::vector<GamePos>& foods, int steps, bool scripted) {
    std::cout << "\n[terminal-game] step=" << steps << (scripted ? " (scripted)" : "")
              << " length=" << snake.size() << " food_left=" << foods.size() << "\n";

    std::vector<std::string> frame = map;
    for (const GamePos& food : foods) {
        if (IsInsideBoard(frame, food) && frame[static_cast<std::size_t>(food.row)][static_cast<std::size_t>(food.col)] == '.') {
            frame[static_cast<std::size_t>(food.row)][static_cast<std::size_t>(food.col)] = '*';
        }
    }

    for (auto it = snake.rbegin(); it != snake.rend(); ++it) {
        if (!IsInsideBoard(frame, *it)) {
            continue;
        }
        frame[static_cast<std::size_t>(it->row)][static_cast<std::size_t>(it->col)] = (it == snake.rbegin()) ? '@' : 'o';
    }

    for (const std::string& line : frame) {
        std::cout << line << "\n";
    }
}

bool ApplySnakeMove(const std::vector<std::string>& map, std::deque<GamePos>* snake, std::vector<GamePos>* foods, char cmd, bool* ate_food) {
    if (snake == nullptr || foods == nullptr || snake->empty()) {
        return false;
    }

    int dr = 0;
    int dc = 0;
    if (cmd == 'w') {
        dr = -1;
    } else if (cmd == 's') {
        dr = 1;
    } else if (cmd == 'a') {
        dc = -1;
    } else if (cmd == 'd') {
        dc = 1;
    } else {
        return false;
    }

    const GamePos head = snake->front();
    const GamePos next{head.row + dr, head.col + dc};
    if (!IsInsideBoard(map, next) || map[static_cast<std::size_t>(next.row)][static_cast<std::size_t>(next.col)] == '#') {
        return false;
    }

    const int food_index = FindFoodIndex(*foods, next);
    const bool grows = food_index >= 0;
    for (std::size_t i = 0; i < snake->size(); ++i) {
        if (SameGamePos((*snake)[i], next)) {
            const bool hits_tail = (i == snake->size() - 1);
            if (!(hits_tail && !grows)) {
                return false;
            }
        }
    }

    snake->push_front(next);
    if (grows) {
        RemoveFoodAt(foods, next);
        if (ate_food != nullptr) {
            *ate_food = true;
        }
    } else {
        snake->pop_back();
        if (ate_food != nullptr) {
            *ate_food = false;
        }
    }

    return true;
}

bool RunTerminalGame(bool scripted) {
    const std::vector<std::string> map = {
        "######################",
        "#....................#",
        "#....................#",
        "#....................#",
        "#....................#",
        "#....................#",
        "#....................#",
        "#....................#",
        "#....................#",
        "#....................#",
        "######################",
    };
    std::deque<GamePos> snake = {GamePos{1, 1}};
    const std::vector<GamePos> route = {
        {1, 1},
        {1, 18},
        {8, 18},
        {8, 3},
        {3, 3},
        {3, 16},
        {7, 16},
        {7, 5},
        {5, 5},
        {5, 14},
        {8, 14},
        {8, 8},
        {6, 8},
        {6, 12},
        {8, 12},
        {8, 10},
    };
    std::vector<GamePos> foods(route.begin() + 1, route.end());
    std::string scripted_moves;
    const auto appendMoves = [&scripted_moves](char move, int count) {
        scripted_moves += std::string(static_cast<std::size_t>(count), move);
    };
    for (std::size_t i = 1; i < route.size(); ++i) {
        const GamePos prev = route[i - 1];
        const GamePos next = route[i];
        if (prev.row == next.row) {
            appendMoves(next.col > prev.col ? 'd' : 'a', std::abs(next.col - prev.col));
        } else {
            appendMoves(next.row > prev.row ? 's' : 'w', std::abs(next.row - prev.row));
        }
    }
    const int max_steps = 128;
    int steps = 0;
    std::size_t scripted_idx = 0;

    mycpu::LogInfo("terminal game started");
    std::cout << "Controls: w/a/s/d, q to quit. Follow the spiral route, eat spaced beans, and grow the snake.\n";
    DrawTerminalGameBoard(map, snake, foods, steps, scripted);

    while (steps < max_steps) {
        char cmd = 0;
        if (scripted) {
            if (scripted_idx >= scripted_moves.size()) {
                break;
            }
            cmd = scripted_moves[scripted_idx++];
            std::cout << "[terminal-game] command=" << cmd << "\n";
        } else {
            std::cout << "[terminal-game] input> ";
            std::string line;
            if (!std::getline(std::cin, line)) {
                mycpu::LogError("terminal game aborted: stdin closed");
                return false;
            }
            if (line.empty()) {
                continue;
            }
            cmd = static_cast<char>(std::tolower(static_cast<unsigned char>(line[0])));
            if (cmd == 'q') {
                mycpu::LogInfo("terminal game quit by user");
                return false;
            }
        }

        bool ate_food = false;
        const bool moved = ApplySnakeMove(map, &snake, &foods, cmd, &ate_food);
        ++steps;
        if (!moved) {
            std::cout << "[terminal-game] blocked move\n";
        } else if (ate_food) {
            std::cout << "[terminal-game] ate bean\n";
        }

        DrawTerminalGameBoard(map, snake, foods, steps, scripted);

        if (foods.empty()) {
            mycpu::LogInfo("terminal game result: PASS");
            std::cout << "[terminal-game] All beans eaten in " << steps << " steps.\n";
            return true;
        }
    }

    mycpu::LogError("terminal game result: FAIL");
    return false;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const mycpu::RunOptions options = mycpu::ParseOptions(argc, argv);
        if (options.help) {
            mycpu::LogInfo(mycpu::BuildHelpText());
            return 0;
        }

        if (options.terminal_game_demo) {
            const bool pass = RunTerminalGame(true);
            return pass ? 0 : 1;
        }

        if (options.terminal_game) {
            const bool pass = RunTerminalGame(false);
            return pass ? 0 : 1;
        }

        mycpu::Cpu cpu(options.mem_size_mb * 1024ULL * 1024ULL);
        cpu.Configure(options.trace, options.stats);

        if (options.selftest) {
            const bool pass = RunSelfTests();
            return pass ? 0 : 1;
        }

        if (options.demo) {
            const bool pass = RunFullDemo();
            return pass ? 0 : 1;
        }

        if (!options.difftest_dump_path.empty()) {
            std::string err;
            if (!cpu.EnableDiffTestDump(options.difftest_dump_path, &err)) {
                mycpu::LogError("failed to enable difftest dump: " + err);
                return 1;
            }
            mycpu::LogInfo("difftest dump enabled: " + options.difftest_dump_path);
        }
        if (!options.difftest_compare_path.empty()) {
            std::string err;
            if (!cpu.EnableDiffTestCompare(options.difftest_compare_path, &err)) {
                mycpu::LogError("failed to enable difftest compare: " + err);
                return 1;
            }
            mycpu::LogInfo("difftest compare enabled: " + options.difftest_compare_path);
        }

        if (!options.elf_path.empty()) {
            std::string err;
            if (!cpu.LoadElf(options.elf_path, &err)) {
                mycpu::LogError("failed to load ELF: " + err);
                return 1;
            }
            mycpu::LogInfo("ELF loaded: " + options.elf_path);
        }

        cpu.Reset();

        if (options.gdb_port > 0 && options.elf_path.empty()) {
            // Keep the process alive for remote attach when no user ELF is loaded.
            cpu.WriteMem32(cpu.ram_base(), EncOff26(0x14, 0));
            cpu.WriteReg(0, 0);
        }

        if (!options.init_state_path.empty()) {
            std::uint64_t init_pc = 0;
            std::array<std::uint64_t, 32> init_regs{};
            std::array<std::uint64_t, 8> init_csrs{};
            std::array<bool, 8> init_csr_valid{};
            std::string err;
            if (!LoadInitStateFile(options.init_state_path, &init_pc, &init_regs, &init_csrs, &init_csr_valid, &err)) {
                mycpu::LogError("failed to parse init-state: " + err);
                return 1;
            }
            if (!ApplyInitState(&cpu, init_pc, init_regs, init_csrs, init_csr_valid, &err)) {
                mycpu::LogError("failed to apply init-state: " + err);
                return 1;
            }
            mycpu::LogInfo("init state loaded: " + options.init_state_path);
        }

        if (options.gdb_port > 0) {
            std::string err;
            if (!cpu.StartGdbStub(options.gdb_port, &err)) {
                mycpu::LogError("failed to start gdb stub: " + err);
                return 1;
            }
            mycpu::LogInfo(cpu.GdbStatus());
        }

        cpu.Run(options.mode == mycpu::RunOptions::Mode::Pipeline, options.max_cycles);

        if (options.gdb_port > 0) {
            cpu.StopGdbStub();
        }

        std::string diff_err;
        if (!cpu.FinalizeDiffTest(&diff_err)) {
            mycpu::LogError("difftest failed: " + diff_err);
            return 1;
        }
        return 0;
    } catch (const std::exception& ex) {
        mycpu::LogError(std::string("fatal: ") + ex.what());
        return 1;
    }
}
