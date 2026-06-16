#include "cpu/alu.hpp"

namespace nanocore {

uint32_t alu_execute(AluOp op, uint32_t a, uint32_t b) {
    const uint32_t shamt = b & 0x1F;
    switch (op) {
        case AluOp::ADD: return a + b;
        case AluOp::SUB: return a - b;
        case AluOp::AND: return a & b;
        case AluOp::OR: return a | b;
        case AluOp::XOR: return a ^ b;
        case AluOp::SLL: return a << shamt;
        case AluOp::SRL: return a >> shamt;
        case AluOp::SRA:
            return static_cast<uint32_t>(static_cast<int32_t>(a) >> shamt);
        case AluOp::SLT:
            return (static_cast<int32_t>(a) < static_cast<int32_t>(b)) ? 1u : 0u;
        case AluOp::SLTU:
            return (a < b) ? 1u : 0u;
    }
    return 0;
}

AluOp alu_op_for(Op op) {
    switch (op) {
        case Op::SUB: return AluOp::SUB;
        case Op::AND: case Op::ANDI: return AluOp::AND;
        case Op::OR: case Op::ORI: return AluOp::OR;
        case Op::XOR: case Op::XORI: return AluOp::XOR;
        case Op::SLL: case Op::SLLI: return AluOp::SLL;
        case Op::SRL: case Op::SRLI: return AluOp::SRL;
        case Op::SRA: case Op::SRAI: return AluOp::SRA;
        case Op::SLT: case Op::SLTI: return AluOp::SLT;
        case Op::SLTU: case Op::SLTIU: return AluOp::SLTU;
        // ADD / ADDI and everything address-like uses addition.
        default: return AluOp::ADD;
    }
}

bool branch_taken(Op op, uint32_t a, uint32_t b) {
    const int32_t sa = static_cast<int32_t>(a);
    const int32_t sb = static_cast<int32_t>(b);
    switch (op) {
        case Op::BEQ: return a == b;
        case Op::BNE: return a != b;
        case Op::BLT: return sa < sb;
        case Op::BGE: return sa >= sb;
        case Op::BLTU: return a < b;
        case Op::BGEU: return a >= b;
        default: return false;
    }
}

}  // namespace nanocore
