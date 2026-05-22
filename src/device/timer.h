#pragma once

#include <cstdint>

namespace mycpu {

class Timer {
public:
    void Configure(std::uint64_t initial, bool periodic);
    void Tick();
    bool interrupt_pending() const;
    void ClearInterrupt();
    std::uint64_t value() const;

private:
    std::uint64_t value_ = 0;
    std::uint64_t reload_ = 0;
    bool periodic_ = false;
    bool pending_ = false;
};

}  // namespace mycpu
