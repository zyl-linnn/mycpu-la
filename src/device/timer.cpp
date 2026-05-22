#include "device/timer.h"

namespace mycpu {

void Timer::Configure(std::uint64_t initial, bool periodic) {
    value_ = initial;
    reload_ = initial;
    periodic_ = periodic;
    pending_ = false;
}

void Timer::Tick() {
    if (value_ == 0) {
        return;
    }

    --value_;
    if (value_ == 0) {
        pending_ = true;
        if (periodic_) {
            value_ = reload_;
        }
    }
}

bool Timer::interrupt_pending() const {
    return pending_;
}

void Timer::ClearInterrupt() {
    pending_ = false;
}

std::uint64_t Timer::value() const {
    return value_;
}

}  // namespace mycpu
