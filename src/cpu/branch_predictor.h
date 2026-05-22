#pragma once

#include <array>
#include <cstdint>

namespace mycpu {

class BranchPredictor {
public:
    bool Predict(std::uint64_t pc) const;
    void Update(std::uint64_t pc, bool taken);

private:
    static constexpr std::size_t kEntries = 1024;
    std::array<std::uint8_t, kEntries> counters_{};
};

}  // namespace mycpu
