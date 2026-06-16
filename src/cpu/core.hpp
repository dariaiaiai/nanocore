// Single-cycle RV32I core -- the architectural reference model.
#pragma once

#include <cstdint>

#include "cpu/registers.hpp"
#include "isa/instructions.hpp"
#include "memory/cache.hpp"
#include "memory/memory.hpp"

namespace nanocore {

struct RunResult {
    uint64_t cycles = 0;
    uint64_t instructions = 0;
    bool halted = false;
};

class SingleCycleCore {
public:
    SingleCycleCore(Memory& mem, Cache& cache) : mem_(mem), cache_(cache) {}

    void reset(uint32_t entry);
    bool step();  // returns false once halted (ECALL/EBREAK)
    RunResult run(uint32_t entry, uint64_t max_instructions = 1'000'000);

    RegisterFile& regs() { return rf_; }
    const RegisterFile& regs() const { return rf_; }
    uint32_t pc() const { return pc_; }
    uint64_t instret() const { return instret_; }

private:
    RegisterFile rf_;
    Memory& mem_;
    Cache& cache_;
    uint32_t pc_ = 0;
    uint64_t instret_ = 0;
    bool halted_ = false;
};

}  // namespace nanocore
