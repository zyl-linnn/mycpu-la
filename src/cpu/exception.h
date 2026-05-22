#pragma once

#include <cstdint>

namespace mycpu {

enum class ExceptionCode : std::uint32_t {
    PIL = 1,
    PIS = 2,
    PIF = 3,
    PPI = 7,
    ADEM = 8,
    ALE = 9,
    ADEF = 10,
    Syscall = 11,
    Break = 12,
    Invalid = 13,
    Tlbr = 0x3F,
    TimerInterrupt = 75,
};

struct ExceptionState {
    bool pending = false;
    bool is_interrupt = false;
    std::uint32_t ecode = 0;
    std::uint64_t badv = 0;
    std::uint32_t bad_inst = 0;
    std::uint64_t fault_pc = 0;
};

}  // namespace mycpu
