#pragma once

#include <cstdint>

namespace mycpu {

class ICache {
public:
    bool Access(std::uint64_t pc);

private:
    std::uint64_t last_line_ = 0;
    bool valid_ = false;
};

}  // namespace mycpu
