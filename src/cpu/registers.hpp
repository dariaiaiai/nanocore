// RV32I architectural register file (x0..x31, x0 hardwired to zero).
#pragma once

#include <array>
#include <cstdint>

namespace nanocore {

class RegisterFile {
public:
    uint32_t read(uint8_t index) const {
        return index == 0 ? 0u : regs_[index];
    }

    void write(uint8_t index, uint32_t value) {
        if (index != 0) {
            regs_[index] = value;
        }
    }

    void reset() { regs_.fill(0); }

    const std::array<uint32_t, 32>& raw() const { return regs_; }

private:
    std::array<uint32_t, 32> regs_{};
};

}  // namespace nanocore
