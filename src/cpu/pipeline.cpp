#include "cpu/pipeline.hpp"

#include "cpu/alu.hpp"
#include "isa/decode.hpp"

namespace nanocore {

void PipelinedCore::reset(uint32_t entry) {
    rf_.reset();
    pc_ = entry;
    stop_fetch_ = false;
    if_id_ = IFID{};
    id_ex_ = IDEX{};
    ex_mem_ = EXMEM{};
    mem_wb_ = MEMWB{};
    stats_ = PipelineStats{};
}

// Forwarding (bypass) unit: prefer the freshest producer (EX/MEM over MEM/WB).
uint32_t PipelinedCore::forward(uint8_t rs, uint32_t reg_value) const {
    if (rs != 0) {
        if (!ex_mem_.bubble && ex_mem_.reg_write && !ex_mem_.is_load &&
            ex_mem_.rd == rs) {
            return ex_mem_.alu;
        }
        if (!mem_wb_.bubble && mem_wb_.reg_write && mem_wb_.rd == rs) {
            return mem_wb_.result;
        }
    }
    return reg_value;
}

bool PipelinedCore::tick() {
    // ---- WB: write back (split-phase: write before this cycle's ID reads) ----
    bool halt_now = false;
    if (!mem_wb_.bubble) {
        const bool is_sys = (mem_wb_.in.op == Op::ECALL || mem_wb_.in.op == Op::EBREAK);
        if (mem_wb_.reg_write) {
            rf_.write(mem_wb_.rd, mem_wb_.result);
        }
        if (is_sys) {
            halt_now = true;  // the trap reached WB; the program has retired
        } else {
            ++stats_.instructions;
        }
    }

    // ---- MEM: data memory access through the cache ----
    MEMWB mem_wb_next;
    if (!ex_mem_.bubble) {
        mem_wb_next.bubble = false;
        mem_wb_next.in = ex_mem_.in;
        mem_wb_next.reg_write = ex_mem_.reg_write;
        mem_wb_next.rd = ex_mem_.rd;
        const Instruction& in = ex_mem_.in;
        if (ex_mem_.is_load) {
            const uint32_t addr = ex_mem_.alu;
            cache_.access(addr, false);
            uint32_t val = 0;
            switch (in.op) {
                case Op::LB: val = static_cast<uint32_t>(
                    static_cast<int32_t>(static_cast<int8_t>(mem_.read8(addr)))); break;
                case Op::LH: val = static_cast<uint32_t>(
                    static_cast<int32_t>(static_cast<int16_t>(mem_.read16(addr)))); break;
                case Op::LW: val = mem_.read32(addr); break;
                case Op::LBU: val = mem_.read8(addr); break;
                case Op::LHU: val = mem_.read16(addr); break;
                default: break;
            }
            mem_wb_next.result = val;
        } else if (in.is_store()) {
            const uint32_t addr = ex_mem_.alu;
            cache_.access(addr, true);
            switch (in.op) {
                case Op::SB: mem_.write8(addr, static_cast<uint8_t>(ex_mem_.store_data)); break;
                case Op::SH: mem_.write16(addr, static_cast<uint16_t>(ex_mem_.store_data)); break;
                case Op::SW: mem_.write32(addr, ex_mem_.store_data); break;
                default: break;
            }
        } else {
            mem_wb_next.result = ex_mem_.alu;
        }
    }

    // ---- EX: ALU + branch/jump resolution with operand forwarding ----
    EXMEM ex_mem_next;
    bool take_branch = false;
    uint32_t branch_target = 0;
    if (!id_ex_.bubble) {
        const Instruction& in = id_ex_.in;
        const uint32_t a = forward(in.rs1, id_ex_.rs1v);
        const uint32_t b = forward(in.rs2, id_ex_.rs2v);
        ex_mem_next.bubble = false;
        ex_mem_next.in = in;
        ex_mem_next.rd = in.rd;
        ex_mem_next.is_load = in.is_load();
        ex_mem_next.reg_write = in.writes_register();
        ex_mem_next.store_data = b;

        uint32_t alu = 0;
        const uint32_t imm = static_cast<uint32_t>(in.imm);
        switch (in.op) {
            case Op::LUI: alu = imm; break;
            case Op::AUIPC: alu = id_ex_.pc + imm; break;
            case Op::JAL:
                alu = id_ex_.pc + 4;
                branch_target = id_ex_.pc + imm;
                take_branch = true;
                break;
            case Op::JALR:
                alu = id_ex_.pc + 4;
                branch_target = (a + imm) & ~1u;
                take_branch = true;
                break;
            case Op::BEQ: case Op::BNE: case Op::BLT:
            case Op::BGE: case Op::BLTU: case Op::BGEU:
                if (branch_taken(in.op, a, b)) {
                    take_branch = true;
                    branch_target = id_ex_.pc + imm;
                }
                break;
            case Op::LB: case Op::LH: case Op::LW: case Op::LBU: case Op::LHU:
            case Op::SB: case Op::SH: case Op::SW:
                alu = a + imm;  // effective address
                break;
            case Op::ADDI: case Op::SLTI: case Op::SLTIU: case Op::XORI:
            case Op::ORI: case Op::ANDI: case Op::SLLI: case Op::SRLI: case Op::SRAI:
                alu = alu_execute(alu_op_for(in.op), a, imm);
                break;
            case Op::ADD: case Op::SUB: case Op::SLL: case Op::SLT: case Op::SLTU:
            case Op::XOR: case Op::SRL: case Op::SRA: case Op::OR: case Op::AND:
                alu = alu_execute(alu_op_for(in.op), a, b);
                break;
            default: break;  // ECALL/EBREAK carry through with no effect
        }
        ex_mem_next.alu = alu;
    }

    // ---- ID: decode, register read, load-use hazard detection ----
    IDEX id_ex_next;
    bool stall = false;
    bool decoded_trap = false;
    if (!if_id_.bubble) {
        const Instruction in = decode(if_id_.raw);
        const bool use1 = in.reads_rs1() && in.rs1 != 0;
        const bool use2 = in.reads_rs2() && in.rs2 != 0;
        if (!id_ex_.bubble && id_ex_.in.is_load() && id_ex_.in.rd != 0 &&
            ((use1 && id_ex_.in.rd == in.rs1) || (use2 && id_ex_.in.rd == in.rs2))) {
            stall = true;  // load-use hazard: bubble one cycle
        }
        if (!stall) {
            id_ex_next.bubble = false;
            id_ex_next.pc = if_id_.pc;
            id_ex_next.in = in;
            id_ex_next.rs1v = rf_.read(in.rs1);
            id_ex_next.rs2v = rf_.read(in.rs2);
            if (in.op == Op::ECALL || in.op == Op::EBREAK) {
                decoded_trap = true;
            }
        }
    }

    // ---- IF: instruction fetch ----
    IFID if_id_next;
    uint32_t pc_next = pc_;
    if (!stop_fetch_) {
        if_id_next.bubble = false;
        if_id_next.pc = pc_;
        if_id_next.raw = mem_.read32(pc_);
        pc_next = pc_ + 4;
    }

    // ---- control/hazard resolution ----
    if (take_branch) {
        // Squash the two younger (wrong-path) instructions in ID and IF.
        if_id_next = IFID{};
        id_ex_next = IDEX{};
        pc_next = branch_target;
        stats_.flushes += 2;
        decoded_trap = false;  // a trap in the shadow is squashed too
    } else if (stall) {
        if_id_next = if_id_;  // hold the instruction in ID
        id_ex_next = IDEX{};  // inject a bubble into EX
        pc_next = pc_;        // re-fetch the same PC
        ++stats_.stalls;
    }

    if (decoded_trap) {
        stop_fetch_ = true;  // stop fetching past ECALL/EBREAK
    }

    // ---- latch ----
    mem_wb_ = mem_wb_next;
    ex_mem_ = ex_mem_next;
    id_ex_ = id_ex_next;
    if_id_ = if_id_next;
    pc_ = pc_next;
    ++stats_.cycles;
    return !halt_now;
}

PipelineStats PipelinedCore::run(uint32_t entry, uint64_t max_cycles) {
    reset(entry);
    while (stats_.cycles < max_cycles) {
        if (!tick()) {
            stats_.halted = true;
            break;
        }
    }
    return stats_;
}

}  // namespace nanocore
