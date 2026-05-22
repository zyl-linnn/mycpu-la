#pragma once

#include "cpu/decode.h"

#include <cstdint>

namespace mycpu {

struct IfId {
    std::uint64_t pc = 0;
    std::uint32_t inst = 0;
    bool predicted_taken = false;
    std::uint64_t predicted_target = 0;
    bool valid = false;
};

struct IdEx {
    std::uint64_t pc = 0;
    std::uint32_t inst = 0;
    DecodedInst decoded;
    bool predicted_taken = false;
    std::uint64_t predicted_target = 0;
    std::uint64_t op_a = 0;
    std::uint64_t op_b = 0;
    std::uint64_t store_data = 0;
    std::uint8_t src1 = 0;
    std::uint8_t src2 = 0;
    bool src1_valid = false;
    bool src2_valid = false;
    bool valid = false;
};

struct ExMem {
    std::uint64_t pc = 0;
    std::uint32_t inst = 0;
    DecodedInst decoded;
    std::uint64_t alu_result = 0;
    std::uint64_t store_data = 0;
    std::uint64_t branch_target = 0;
    std::uint8_t dest_reg = 0;
    std::uint8_t mem_width = 0;
    bool reg_write = false;
    bool mem_read = false;
    bool mem_write = false;
    bool load_unsigned = false;
    bool branch_taken = false;
    bool redirect = false;
    std::uint64_t redirect_pc = 0;
    bool halt = false;
    bool valid = false;
};

struct MemWb {
    std::uint64_t pc = 0;
    std::uint32_t inst = 0;
    DecodedInst decoded;
    std::uint64_t write_data = 0;
    std::uint8_t dest_reg = 0;
    bool reg_write = false;
    bool halt = false;
    bool valid = false;
};

}  // namespace mycpu
