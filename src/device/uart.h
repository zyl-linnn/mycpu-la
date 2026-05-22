#pragma once

#include <cstdint>
#include <string>

namespace mycpu {

class Uart {
public:
    void WriteData(std::uint8_t value);
    std::uint8_t ReadData() const;
    std::uint8_t ReadLsr() const;

    const std::string& output() const;

private:
    std::uint8_t last_data_ = 0;
    std::string output_;
};

}  // namespace mycpu
