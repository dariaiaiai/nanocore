#include "isa/decode.hpp"

namespace nanocore {

// Sign-extend the low `bits` bits of `value`.
static int32_t sign_extend(uint32_t value, int bits) {
    const uint32_t m = 1u << (bits - 1);
    return static_cast<int32_t>((value ^ m) - m);
}

static InstrType type_of(Opcode opc) {
    switch (opc) {
        case Opcode::OP: return InstrType::R;
        case Opcode::OP_IMM:
        case Opcode::LOAD:
        case Opcode::JALR:
        case Opcode::SYSTEM: return InstrType::I;
        case Opcode::STORE: return InstrType::S;
        case Opcode::BRANCH: return InstrType::B;
        case Opcode::LUI:
        case Opcode::AUIPC: return InstrType::U;
        case Opcode::JAL: return InstrType::J;
        default: return InstrType::UNKNOWN;
    }
}

static int32_t immediate(uint32_t w, InstrType t) {
    switch (t) {
        case InstrType::I:
            return sign_extend(w >> 20, 12);
        case InstrType::S:
            return sign_extend(((w >> 25) << 5) | ((w >> 7) & 0x1F), 12);
        case InstrType::B: {
            uint32_t imm = ((w >> 31) & 0x1) << 12 | ((w >> 7) & 0x1) << 11 |
                           ((w >> 25) & 0x3F) << 5 | ((w >> 8) & 0xF) << 1;
            return sign_extend(imm, 13);
        }
        case InstrType::U:
            return static_cast<int32_t>(w & 0xFFFFF000u);
        case InstrType::J: {
            uint32_t imm = ((w >> 31) & 0x1) << 20 | ((w >> 12) & 0xFF) << 12 |
                           ((w >> 20) & 0x1) << 11 | ((w >> 21) & 0x3FF) << 1;
            return sign_extend(imm, 21);
        }
        default:
            return 0;
    }
}

static Op decode_op(Opcode opc, uint8_t f3, uint8_t f7) {
    switch (opc) {
        case Opcode::LUI: return Op::LUI;
        case Opcode::AUIPC: return Op::AUIPC;
        case Opcode::JAL: return Op::JAL;
        case Opcode::JALR: return Op::JALR;
        case Opcode::BRANCH:
            switch (f3) {
                case 0x0: return Op::BEQ;
                case 0x1: return Op::BNE;
                case 0x4: return Op::BLT;
                case 0x5: return Op::BGE;
                case 0x6: return Op::BLTU;
                case 0x7: return Op::BGEU;
            }
            return Op::UNKNOWN;
        case Opcode::LOAD:
            switch (f3) {
                case 0x0: return Op::LB;
                case 0x1: return Op::LH;
                case 0x2: return Op::LW;
                case 0x4: return Op::LBU;
                case 0x5: return Op::LHU;
            }
            return Op::UNKNOWN;
        case Opcode::STORE:
            switch (f3) {
                case 0x0: return Op::SB;
                case 0x1: return Op::SH;
                case 0x2: return Op::SW;
            }
            return Op::UNKNOWN;
        case Opcode::OP_IMM:
            switch (f3) {
                case 0x0: return Op::ADDI;
                case 0x2: return Op::SLTI;
                case 0x3: return Op::SLTIU;
                case 0x4: return Op::XORI;
                case 0x6: return Op::ORI;
                case 0x7: return Op::ANDI;
                case 0x1: return Op::SLLI;
                case 0x5: return (f7 & 0x20) ? Op::SRAI : Op::SRLI;
            }
            return Op::UNKNOWN;
        case Opcode::OP:
            switch (f3) {
                case 0x0: return (f7 & 0x20) ? Op::SUB : Op::ADD;
                case 0x1: return Op::SLL;
                case 0x2: return Op::SLT;
                case 0x3: return Op::SLTU;
                case 0x4: return Op::XOR;
                case 0x5: return (f7 & 0x20) ? Op::SRA : Op::SRL;
                case 0x6: return Op::OR;
                case 0x7: return Op::AND;
            }
            return Op::UNKNOWN;
        case Opcode::SYSTEM:
            // ECALL vs EBREAK is distinguished by the immediate in decode().
            return Op::ECALL;
        default:
            return Op::UNKNOWN;
    }
}

Instruction decode(uint32_t word) {
    Instruction in;
    in.raw = word;
    const Opcode opc = static_cast<Opcode>(word & 0x7F);
    in.type = type_of(opc);
    in.rd = (word >> 7) & 0x1F;
    in.funct3 = (word >> 12) & 0x7;
    in.rs1 = (word >> 15) & 0x1F;
    in.rs2 = (word >> 20) & 0x1F;
    in.funct7 = (word >> 25) & 0x7F;
    in.imm = immediate(word, in.type);
    in.op = decode_op(opc, in.funct3, in.funct7);
    if (opc == Opcode::SYSTEM) {
        in.op = (in.imm == 0) ? Op::ECALL : Op::EBREAK;
    }
    return in;
}

}  // namespace nanocore
