#include <gtest/gtest.h>

#include <string>

#include "assembler/assembler.hpp"
#include "cpu/core.hpp"
#include "cpu/pipeline.hpp"
#include "loader/loader.hpp"
#include "memory/cache.hpp"
#include "memory/memory.hpp"

using namespace nanocore;

namespace {

// Run a program on both cores and assert the pipeline matches the single-cycle
// reference architecturally (registers + data memory) and in cache behaviour.
void expect_equivalent(const AssembledProgram& p) {
    Memory m_sc(1u << 18), m_pp(1u << 18);
    Cache c_sc(16, 2, 16), c_pp(16, 2, 16);
    load_program(m_sc, p);
    load_program(m_pp, p);

    SingleCycleCore sc(m_sc, c_sc);
    PipelinedCore pp(m_pp, c_pp);
    sc.run(p.entry);
    PipelineStats ps = pp.run(p.entry);
    ASSERT_TRUE(ps.halted);

    for (int r = 0; r < 32; ++r) {
        EXPECT_EQ(sc.regs().read(static_cast<uint8_t>(r)),
                  pp.regs().read(static_cast<uint8_t>(r)))
            << "register x" << r << " differs";
    }
    for (uint32_t a = 0x1000; a < 0x1040; a += 4) {
        EXPECT_EQ(m_sc.read32(a), m_pp.read32(a)) << "memory @ 0x" << std::hex << a;
    }
    // Identical data-access stream => identical cache statistics.
    EXPECT_EQ(c_sc.stats().accesses, c_pp.stats().accesses);
    EXPECT_EQ(c_sc.stats().hits, c_pp.stats().hits);
    EXPECT_EQ(c_sc.stats().misses, c_pp.stats().misses);
}

PipelineStats run_pipe(const std::string& src, RegisterFile* out = nullptr) {
    AssembledProgram p = assemble(src);
    Memory mem(1u << 16);
    Cache cache(16, 2, 16);
    load_program(mem, p);
    PipelinedCore pp(mem, cache);
    PipelineStats s = pp.run(p.entry);
    if (out) *out = pp.regs();
    return s;
}

}  // namespace

TEST(Pipeline, ForwardingResolvesHazardsWithoutStalls) {
    // Back-to-back dependent ALU ops; the bypass unit must avoid any stall.
    RegisterFile rf;
    PipelineStats s = run_pipe(
        "addi x1, x0, 10\n"
        "addi x2, x1, 20\n"
        "add  x3, x2, x1\n"
        "ecall\n",
        &rf);
    EXPECT_EQ(rf.read(3), 40u);
    EXPECT_EQ(s.stalls, 0u);  // forwarding, not stalling
}

TEST(Pipeline, LoadUseInsertsExactlyOneStall) {
    RegisterFile rf;
    PipelineStats s = run_pipe(
        "li   x6, 256\n"
        "li   x1, 42\n"
        "sw   x1, 0(x6)\n"
        "lw   x2, 0(x6)\n"
        "addi x3, x2, 1\n"   // consumes the load result -> 1 bubble
        "ecall\n",
        &rf);
    EXPECT_EQ(rf.read(3), 43u);
    EXPECT_EQ(s.stalls, 1u);
}

TEST(Pipeline, BranchTakenSquashesShadow) {
    // The instruction in the branch shadow must not commit.
    RegisterFile rf;
    run_pipe(
        "    beq x0, x0, skip\n"
        "    addi x5, x0, 999\n"   // squashed; must NOT execute
        "skip:\n"
        "    addi x6, x0, 7\n"
        "    ecall\n",
        &rf);
    EXPECT_EQ(rf.read(5), 0u);   // shadow instruction never ran
    EXPECT_EQ(rf.read(6), 7u);
}

TEST(Pipeline, MatchesSingleCycleOnFib) {
    expect_equivalent(assemble_file(NANOCORE_PROGRAMS_DIR "/fib.s"));
}

TEST(Pipeline, MatchesSingleCycleOnSort) {
    expect_equivalent(assemble_file(NANOCORE_PROGRAMS_DIR "/sort.s"));
}

TEST(Pipeline, MatchesSingleCycleOnMatmul) {
    expect_equivalent(assemble_file(NANOCORE_PROGRAMS_DIR "/matmul.s"));
}

TEST(Pipeline, SortProducesSortedArray) {
    AssembledProgram p = assemble_file(NANOCORE_PROGRAMS_DIR "/sort.s");
    Memory mem(1u << 18);
    Cache cache(16, 2, 16);
    load_program(mem, p);
    PipelinedCore pp(mem, cache);
    pp.run(p.entry);
    const uint32_t expected[6] = {1, 2, 3, 5, 8, 9};
    for (int i = 0; i < 6; ++i) {
        EXPECT_EQ(mem.read32(0x1000 + 4 * i), expected[i]);
    }
}

TEST(Pipeline, MatmulProducesCorrectProduct) {
    AssembledProgram p = assemble_file(NANOCORE_PROGRAMS_DIR "/matmul.s");
    Memory mem(1u << 18);
    Cache cache(16, 2, 16);
    load_program(mem, p);
    PipelinedCore pp(mem, cache);
    pp.run(p.entry);
    const uint32_t expected[4] = {19, 22, 43, 50};  // [[1,2],[3,4]] x [[5,6],[7,8]]
    for (int i = 0; i < 4; ++i) {
        EXPECT_EQ(mem.read32(0x1020 + 4 * i), expected[i]);
    }
}

TEST(Pipeline, CpiAbovePerfectDueToHazards) {
    PipelineStats s = run_pipe(
        "li x6, 256\n li x1, 1\n sw x1, 0(x6)\n lw x2, 0(x6)\n addi x3, x2, 1\n ecall\n");
    // A real pipeline with stalls/flushes has CPI >= 1.
    EXPECT_GT(s.cycles, s.instructions);
}
