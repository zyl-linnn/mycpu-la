#pragma once

#include <cstdint>
#include <string>

namespace mycpu {

class Memory;

class ElfLoader {
public:
    bool Load64(const std::string& path, Memory& memory, std::uint64_t* entry_pc, std::string* error) const;
};

}  // namespace mycpu
