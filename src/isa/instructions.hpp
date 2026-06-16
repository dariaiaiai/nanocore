// RV32I instruction definitions: opcodes, operation set and the decoded form.
#pragma once

#include <cstdint>
#include <string>

namespace nanocore {

// Base opcodes (instruction[6:0]).
enum class Opcode : uint32_t {
    LUI = 0x37,
    AUIPC = 0x17,
    JAL = 0x6F,
    JALR = 0x67,
    BRANCH = 0x63,
    LOAD = 0x03,
    STORE = 0x23,
    OP_IMM = 0x13,
    OP = 0x33,
    SYSTEM = 0x73,
};

// Instruction encoding formats.
enum class InstrType { R, I, S, B, U, J, UNKNOWN };

// The concrete RV32I operation a decoded instruction performs.
enum class Op {
    LUI, AUIPC, JAL, JALR,
    BEQ, BNE, BLT, BGE, BLTU, BGEU,
    LB, LH, LW, LBU, LHU,
    SB, SH, SW,
    ADDI, SLTI, SLTIU, XORI, ORI, ANDI, SLLI, SRLI, SRAI,
    ADD, SUB, SLL, SLT, SLTU, XOR, SRL, SRA, OR, AND,
    ECALL, EBREAK,
    UNKNOWN
};

// A fully decoded instruction.
struct Instruction {
    uint32_t raw = 0;
    Op op = Op::UNKNOWN;
    InstrType type = InstrType::UNKNOWN;
    uint8_t rd = 0;
    uint8_t rs1 = 0;
    uint8_t rs2 = 0;
    uint8_t funct3 = 0;
    uint8_t funct7 = 0;
    int32_t imm = 0;

    bool writes_register() const;
    bool reads_rs1() const;
    bool reads_rs2() const;
    bool is_load() const;
    bool is_store() const;
    bool is_branch() const;  // conditional branch
    bool is_jump() const;    // JAL / JALR
};

const char* op_name(Op op);

}  // namespace nanocore
