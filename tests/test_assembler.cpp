#include <gtest/gtest.h>

#include "assembler/assembler.hpp"
#include "cpu/core.hpp"
#include "isa/decode.hpp"
#include "loader/loader.hpp"
#include "memory/cache.hpp"

using namespace nanocore;

static uint32_t assemble_one(const std::string& src) {
    return assemble(src).words().at(0);
}

TEST(Assembler, ExactEncodings) {
    EXPECT_EQ(assemble_one("addi x1, x0, 5"), 0x00500093u);
    EXPECT_EQ(assemble_one("add x3, x1, x2"), 0x002081B3u);
    EXPECT_EQ(assemble_one("sub x3, x1, x2"), 0x402081B3u);
    EXPECT_EQ(assemble_one("lw x5, 8(x6)"), 0x00832283u);
    EXPECT_EQ(assemble_one("sw x5, 12(x6)"), 0x00532623u);
    EXPECT_EQ(assemble_one("nop"), 0x00000013u);
    EXPECT_EQ(assemble_one("ecall"), 0x00000073u);
}

TEST(Assembler, AbiRegisterNames) {
    // addi a0, zero, 5  == addi x10, x0, 5
    EXPECT_EQ(assemble_one("addi a0, zero, 5"), 0x00500513u);
    // mv (pseudo) -> addi
    EXPECT_EQ(assemble_one("mv t0, t1"), assemble_one("addi t0, t1, 0"));
}

TEST(Assembler, LiSmallAndLarge) {
    // small immediate fits in one addi
    AssembledProgram small = assemble("li t0, 100");
    EXPECT_EQ(small.words().size(), 1u);
    // large immediate expands to lui + addi
    AssembledProgram big = assemble("li t0, 0x12345");
    EXPECT_EQ(big.words().size(), 2u);
}

TEST(Assembler, LabelResolutionBranchOffset) {
    // The branch to a forward label must encode the correct PC-relative offset.
    const char* src =
        "    beq x1, x2, target\n"
        "    nop\n"
        "    nop\n"
        "target:\n"
        "    addi x3, x0, 1\n";
    AssembledProgram p = assemble(src);
    Instruction b = decode(p.words().at(0));
    EXPECT_EQ(b.op, Op::BEQ);
    EXPECT_EQ(b.imm, 12);  // 3 instructions ahead * 4 bytes
}

TEST(Assembler, AssembleAndRunFibonacci) {
    const char* src =
        "    li a7, 10\n"
        "    li t0, 0\n"
        "    li t1, 1\n"
        "    li t2, 0\n"
        "loop:\n"
        "    bge t2, a7, done\n"
        "    add t3, t0, t1\n"
        "    mv t0, t1\n"
        "    mv t1, t3\n"
        "    addi t2, t2, 1\n"
        "    j loop\n"
        "done:\n"
        "    mv a0, t0\n"
        "    ecall\n";
    AssembledProgram p = assemble(src);
    Memory mem(1u << 16);
    Cache cache(8, 1, 16);
    load_program(mem, p);
    SingleCycleCore core(mem, cache);
    core.run(p.entry);
    EXPECT_EQ(core.regs().read(10), 55u);  // a0 == fib(10)
}

TEST(Assembler, LargeImmediateRoundTrips) {
    AssembledProgram p = assemble("li t0, 0xDEAD\n addi t0, t0, 0\n ecall");
    Memory mem(1u << 16);
    Cache cache(8, 1, 16);
    load_program(mem, p);
    SingleCycleCore core(mem, cache);
    core.run(p.entry);
    EXPECT_EQ(core.regs().read(5), 0xDEADu);  // t0 == x5
}
