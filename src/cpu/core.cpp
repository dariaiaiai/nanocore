#include "cpu/core.hpp"

#include "cpu/alu.hpp"
#include "isa/decode.hpp"

namespace nanocore {

void SingleCycleCore::reset(uint32_t entry) {
    rf_.reset();
    pc_ = entry;
    instret_ = 0;
    halted_ = false;
}

bool SingleCycleCore::step() {
    if (halted_) {
        return false;
    }
    const Instruction in = decode(mem_.read32(pc_));
    const uint32_t a = rf_.read(in.rs1);
    const uint32_t b = rf_.read(in.rs2);
    uint32_t next_pc = pc_ + 4;

    switch (in.op) {
        case Op::LUI:
            rf_.write(in.rd, static_cast<uint32_t>(in.imm));
            break;
        case Op::AUIPC:
            rf_.write(in.rd, pc_ + static_cast<uint32_t>(in.imm));
            break;
        case Op::JAL:
            rf_.write(in.rd, pc_ + 4);
            next_pc = pc_ + static_cast<uint32_t>(in.imm);
            break;
        case Op::JALR:
            rf_.write(in.rd, pc_ + 4);
            next_pc = (a + static_cast<uint32_t>(in.imm)) & ~1u;
            break;
        case Op::BEQ: case Op::BNE: case Op::BLT:
        case Op::BGE: case Op::BLTU: case Op::BGEU:
            if (branch_taken(in.op, a, b)) {
                next_pc = pc_ + static_cast<uint32_t>(in.imm);
            }
            break;
        case Op::LB: case Op::LH: case Op::LW: case Op::LBU: case Op::LHU: {
            const uint32_t addr = a + static_cast<uint32_t>(in.imm);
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
            rf_.write(in.rd, val);
            break;
        }
        case Op::SB: case Op::SH: case Op::SW: {
            const uint32_t addr = a + static_cast<uint32_t>(in.imm);
            cache_.access(addr, true);
            switch (in.op) {
                case Op::SB: mem_.write8(addr, static_cast<uint8_t>(b)); break;
                case Op::SH: mem_.write16(addr, static_cast<uint16_t>(b)); break;
                case Op::SW: mem_.write32(addr, b); break;
                default: break;
            }
            break;
        }
        case Op::ADDI: case Op::SLTI: case Op::SLTIU: case Op::XORI:
        case Op::ORI: case Op::ANDI: case Op::SLLI: case Op::SRLI: case Op::SRAI:
            rf_.write(in.rd, alu_execute(alu_op_for(in.op), a,
                                         static_cast<uint32_t>(in.imm)));
            break;
        case Op::ADD: case Op::SUB: case Op::SLL: case Op::SLT: case Op::SLTU:
        case Op::XOR: case Op::SRL: case Op::SRA: case Op::OR: case Op::AND:
            rf_.write(in.rd, alu_execute(alu_op_for(in.op), a, b));
            break;
        case Op::ECALL: case Op::EBREAK:
            halted_ = true;
            return false;
        default:
            halted_ = true;
            return false;
    }

    pc_ = next_pc;
    ++instret_;
    return true;
}

RunResult SingleCycleCore::run(uint32_t entry, uint64_t max_instructions) {
    reset(entry);
    RunResult r;
    while (r.instructions < max_instructions && step()) {
        ++r.instructions;
    }
    r.cycles = r.instructions;  // single-cycle: 1 cycle per instruction
    r.halted = halted_;
    return r;
}

}  // namespace nanocore
