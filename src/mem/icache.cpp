#include "mem/icache.h"

namespace mycpu {

bool ICache::Access(std::uint64_t pc) {
    const std::uint64_t line = pc >> 6;
    if (valid_ && line == last_line_) {
        return true;
    }
    last_line_ = line;
    valid_ = true;
    return false;
}

}  // namespace mycpu
