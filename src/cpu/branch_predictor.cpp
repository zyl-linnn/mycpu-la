#include "cpu/branch_predictor.h"

namespace mycpu {

bool BranchPredictor::Predict(std::uint64_t pc) const {
    const auto idx = static_cast<std::size_t>((pc >> 2) & (kEntries - 1));
    return counters_[idx] >= 2;
}

void BranchPredictor::Update(std::uint64_t pc, bool taken) {
    const auto idx = static_cast<std::size_t>((pc >> 2) & (kEntries - 1));
    auto& state = counters_[idx];
    if (taken && state < 3) {
        ++state;
    } else if (!taken && state > 0) {
        --state;
    }
}

}  // namespace mycpu
