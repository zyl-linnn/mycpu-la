#include "device/uart.h"

#include <iostream>

namespace mycpu {

void Uart::WriteData(std::uint8_t value) {
    last_data_ = value;
    output_.push_back(static_cast<char>(value));
    if (value == '\n') {
        std::cout << '\r';
    }
    std::cout << static_cast<char>(value);
    std::cout.flush();
}

std::uint8_t Uart::ReadData() const {
    return last_data_;
}

std::uint8_t Uart::ReadLsr() const {
    return 0x60;
}

const std::string& Uart::output() const {
    return output_;
}

}  // namespace mycpu
