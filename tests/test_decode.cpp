#include <gtest/gtest.h>

#include "isa/decode.hpp"

using namespace nanocore;

TEST(Decode, IType) {
    // addi x1, x0, 5  -> 0x00500093
    Instruction in = decode(0x00500093);
    EXPECT_EQ(in.op, Op::ADDI);
    EXPECT_EQ(in.type, InstrType::I);
    EXPECT_EQ(in.rd, 1);
    EXPECT_EQ(in.rs1, 0);
    EXPECT_EQ(in.imm, 5);
}

TEST(Decode, ITypeNegativeImmediate) {
    // addi x5, x6, -1 -> imm sign-extended to 0xFFFFFFFF
    Instruction in = decode(0xFFF30293);
    EXPECT_EQ(in.op, Op::ADDI);
    EXPECT_EQ(in.rd, 5);
    EXPECT_EQ(in.rs1, 6);
    EXPECT_EQ(in.imm, -1);
}

TEST(Decode, RType) {
    // add x3, x1, x2 -> 0x002081B3
    Instruction in = decode(0x002081B3);
    EXPECT_EQ(in.op, Op::ADD);
    EXPECT_EQ(in.type, InstrType::R);
    EXPECT_EQ(in.rd, 3);
    EXPECT_EQ(in.rs1, 1);
    EXPECT_EQ(in.rs2, 2);

    // sub x3, x1, x2 -> funct7 0x20
    EXPECT_EQ(decode(0x402081B3).op, Op::SUB);
}

TEST(Decode, LoadStore) {
    // lw x5, 8(x6) -> 0x00832283
    Instruction lw = decode(0x00832283);
    EXPECT_EQ(lw.op, Op::LW);
    EXPECT_TRUE(lw.is_load());
    EXPECT_EQ(lw.rd, 5);
    EXPECT_EQ(lw.rs1, 6);
    EXPECT_EQ(lw.imm, 8);

    // sw x5, 12(x6) -> 0x00532623
    Instruction sw = decode(0x00532623);
    EXPECT_EQ(sw.op, Op::SW);
    EXPECT_TRUE(sw.is_store());
    EXPECT_EQ(sw.rs1, 6);
    EXPECT_EQ(sw.rs2, 5);
    EXPECT_EQ(sw.imm, 12);
}

TEST(Decode, Branch) {
    // beq x1, x2, +8  : imm 8
    // encoding: imm[12|10:5] rs2 rs1 000 imm[4:1|11] 1100011
    uint32_t word = (0u << 31) | (0u << 25) | (2u << 20) | (1u << 15) | (0u << 12) |
                    (4u << 8) | (0u << 7) | 0x63;
    Instruction in = decode(word);
    EXPECT_EQ(in.op, Op::BEQ);
    EXPECT_EQ(in.type, InstrType::B);
    EXPECT_EQ(in.imm, 8);
}

TEST(Decode, UTypeLui) {
    // lui x7, 0x12345 -> places 0x12345000
    uint32_t word = (0x12345u << 12) | (7u << 7) | 0x37;
    Instruction in = decode(word);
    EXPECT_EQ(in.op, Op::LUI);
    EXPECT_EQ(in.type, InstrType::U);
    EXPECT_EQ(in.rd, 7);
    EXPECT_EQ(static_cast<uint32_t>(in.imm), 0x12345000u);
}

TEST(Decode, JTypeJal) {
    // jal x1, +0x100
    int32_t off = 0x100;
    uint32_t u = static_cast<uint32_t>(off);
    uint32_t word = (((u >> 20) & 1) << 31) | (((u >> 1) & 0x3FF) << 21) |
                    (((u >> 11) & 1) << 20) | (((u >> 12) & 0xFF) << 12) |
                    (1u << 7) | 0x6F;
    Instruction in = decode(word);
    EXPECT_EQ(in.op, Op::JAL);
    EXPECT_EQ(in.type, InstrType::J);
    EXPECT_EQ(in.rd, 1);
    EXPECT_EQ(in.imm, 0x100);
}

TEST(Decode, SystemEcallEbreak) {
    EXPECT_EQ(decode(0x00000073).op, Op::ECALL);
    EXPECT_EQ(decode(0x00100073).op, Op::EBREAK);
}
