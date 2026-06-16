// Cycle-accurate 5-stage RV32I pipeline: IF / ID / EX / MEM / WB.
//
// Computer-Engineering core: a hazard-detection unit inserts load-use stalls and
// a forwarding (bypass) unit resolves EX/MEM and MEM/WB data hazards without
// stalling. Control hazards are handled by resolving branches/jumps in EX and
// squashing the two younger instructions. The architectural result is identical
// to the single-cycle reference; only the cycle count differs.
#pragma once

#include <cstdint>

#include "cpu/core.hpp"  // RunResult
#include "cpu/registers.hpp"
#include "isa/instructions.hpp"
#include "memory/cache.hpp"
#include "memory/memory.hpp"

namespace nanocore {

struct PipelineStats {
    uint64_t cycles = 0;
    uint64_t instructions = 0;
    uint64_t stalls = 0;        // load-use bubble cycles
    uint64_t flushes = 0;       // squashed instructions from taken control flow
    bool halted = false;

    double cpi() const {
        return instructions ? static_cast<double>(cycles) / static_cast<double>(instructions)
                            : 0.0;
    }
};

class PipelinedCore {
public:
    PipelinedCore(Memory& mem, Cache& cache) : mem_(mem), cache_(cache) {}

    void reset(uint32_t entry);
    PipelineStats run(uint32_t entry, uint64_t max_cycles = 4'000'000);

    RegisterFile& regs() { return rf_; }
    const RegisterFile& regs() const { return rf_; }
    const PipelineStats& stats() const { return stats_; }

private:
    // Pipeline latches.
    struct IFID {
        bool bubble = true;
        uint32_t pc = 0;
        uint32_t raw = 0;
    };
    struct IDEX {
        bool bubble = true;
        uint32_t pc = 0;
        Instruction in;
        uint32_t rs1v = 0;
        uint32_t rs2v = 0;
    };
    struct EXMEM {
        bool bubble = true;
        Instruction in;
        uint32_t alu = 0;
        uint32_t store_data = 0;
        bool reg_write = false;
        bool is_load = false;
        uint8_t rd = 0;
    };
    struct MEMWB {
        bool bubble = true;
        Instruction in;
        uint32_t result = 0;
        bool reg_write = false;
        uint8_t rd = 0;
    };

    bool tick();
    uint32_t forward(uint8_t rs, uint32_t reg_value) const;

    RegisterFile rf_;
    Memory& mem_;
    Cache& cache_;
    uint32_t pc_ = 0;
    bool stop_fetch_ = false;
    IFID if_id_;
    IDEX id_ex_;
    EXMEM ex_mem_;
    MEMWB mem_wb_;
    PipelineStats stats_;
};

}  // namespace nanocore
