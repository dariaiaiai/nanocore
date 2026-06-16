#include <gtest/gtest.h>

#include "cpu/alu.hpp"

using namespace nanocore;

TEST(Alu, Arithmetic) {
    EXPECT_EQ(alu_execute(AluOp::ADD, 5, 7), 12u);
    EXPECT_EQ(alu_execute(AluOp::SUB, 5, 7), static_cast<uint32_t>(-2));
    EXPECT_EQ(alu_execute(AluOp::AND, 0xF0, 0x3C), 0x30u);
    EXPECT_EQ(alu_execute(AluOp::OR, 0xF0, 0x0C), 0xFCu);
    EXPECT_EQ(alu_execute(AluOp::XOR, 0xFF, 0x0F), 0xF0u);
}

TEST(Alu, Shifts) {
    EXPECT_EQ(alu_execute(AluOp::SLL, 1, 4), 16u);
    EXPECT_EQ(alu_execute(AluOp::SRL, 0x80000000u, 4), 0x08000000u);
    // arithmetic right shift preserves the sign bit
    EXPECT_EQ(alu_execute(AluOp::SRA, 0x80000000u, 4), 0xF8000000u);
    // only the low 5 bits of the shift amount are used
    EXPECT_EQ(alu_execute(AluOp::SLL, 1, 32 + 3), 8u);
}

TEST(Alu, SetLessThan) {
    EXPECT_EQ(alu_execute(AluOp::SLT, static_cast<uint32_t>(-1), 1), 1u);   // signed
    EXPECT_EQ(alu_execute(AluOp::SLT, 1, static_cast<uint32_t>(-1)), 0u);
    EXPECT_EQ(alu_execute(AluOp::SLTU, static_cast<uint32_t>(-1), 1), 0u);  // unsigned
    EXPECT_EQ(alu_execute(AluOp::SLTU, 1, 2), 1u);
}

TEST(Alu, BranchPredicates) {
    EXPECT_TRUE(branch_taken(Op::BEQ, 4, 4));
    EXPECT_FALSE(branch_taken(Op::BEQ, 4, 5));
    EXPECT_TRUE(branch_taken(Op::BNE, 4, 5));
    EXPECT_TRUE(branch_taken(Op::BLT, static_cast<uint32_t>(-1), 0));   // signed
    EXPECT_FALSE(branch_taken(Op::BLTU, static_cast<uint32_t>(-1), 0)); // unsigned
    EXPECT_TRUE(branch_taken(Op::BGE, 5, 5));
    EXPECT_TRUE(branch_taken(Op::BGEU, 0xFFFFFFFFu, 1));
}

TEST(Alu, OpcodeMapping) {
    EXPECT_EQ(alu_op_for(Op::SUB), AluOp::SUB);
    EXPECT_EQ(alu_op_for(Op::ADD), AluOp::ADD);
    EXPECT_EQ(alu_op_for(Op::ADDI), AluOp::ADD);
    EXPECT_EQ(alu_op_for(Op::SRAI), AluOp::SRA);
    EXPECT_EQ(alu_op_for(Op::SLTIU), AluOp::SLTU);
}
