#include "isa/instructions.hpp"

namespace nanocore {

bool Instruction::writes_register() const {
    switch (op) {
        case Op::SB: case Op::SH: case Op::SW:
        case Op::BEQ: case Op::BNE: case Op::BLT:
        case Op::BGE: case Op::BLTU: case Op::BGEU:
        case Op::ECALL: case Op::EBREAK: case Op::UNKNOWN:
            return false;
        default:
            return rd != 0;
    }
}

bool Instruction::reads_rs1() const {
    switch (type) {
        case InstrType::R: case InstrType::I: case InstrType::S: case InstrType::B:
            return true;   // R/I/S/B all read rs1 (JALR, loads, OP-IMM included)
        default:
            return false;  // U (LUI/AUIPC) and J (JAL) do not read rs1
    }
}

bool Instruction::reads_rs2() const {
    return type == InstrType::R || type == InstrType::S || type == InstrType::B;
}

bool Instruction::is_load() const {
    switch (op) {
        case Op::LB: case Op::LH: case Op::LW: case Op::LBU: case Op::LHU:
            return true;
        default:
            return false;
    }
}

bool Instruction::is_store() const {
    switch (op) {
        case Op::SB: case Op::SH: case Op::SW:
            return true;
        default:
            return false;
    }
}

bool Instruction::is_branch() const {
    switch (op) {
        case Op::BEQ: case Op::BNE: case Op::BLT:
        case Op::BGE: case Op::BLTU: case Op::BGEU:
            return true;
        default:
            return false;
    }
}

bool Instruction::is_jump() const {
    return op == Op::JAL || op == Op::JALR;
}

const char* op_name(Op op) {
    switch (op) {
        case Op::LUI: return "lui";
        case Op::AUIPC: return "auipc";
        case Op::JAL: return "jal";
        case Op::JALR: return "jalr";
        case Op::BEQ: return "beq";
        case Op::BNE: return "bne";
        case Op::BLT: return "blt";
        case Op::BGE: return "bge";
        case Op::BLTU: return "bltu";
        case Op::BGEU: return "bgeu";
        case Op::LB: return "lb";
        case Op::LH: return "lh";
        case Op::LW: return "lw";
        case Op::LBU: return "lbu";
        case Op::LHU: return "lhu";
        case Op::SB: return "sb";
        case Op::SH: return "sh";
        case Op::SW: return "sw";
        case Op::ADDI: return "addi";
        case Op::SLTI: return "slti";
        case Op::SLTIU: return "sltiu";
        case Op::XORI: return "xori";
        case Op::ORI: return "ori";
        case Op::ANDI: return "andi";
        case Op::SLLI: return "slli";
        case Op::SRLI: return "srli";
        case Op::SRAI: return "srai";
        case Op::ADD: return "add";
        case Op::SUB: return "sub";
        case Op::SLL: return "sll";
        case Op::SLT: return "slt";
        case Op::SLTU: return "sltu";
        case Op::XOR: return "xor";
        case Op::SRL: return "srl";
        case Op::SRA: return "sra";
        case Op::OR: return "or";
        case Op::AND: return "and";
        case Op::ECALL: return "ecall";
        case Op::EBREAK: return "ebreak";
        default: return "unknown";
    }
}

}  // namespace nanocore
