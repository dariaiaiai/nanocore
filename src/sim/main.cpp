// NanoCore CLI: assemble a program, run it on the single-cycle and pipelined
// cores, and report the register file, cycle count and cache statistics.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "cpu/core.hpp"
#include "cpu/pipeline.hpp"
#include "loader/loader.hpp"
#include "memory/cache.hpp"
#include "memory/memory.hpp"

using namespace nanocore;

static const char* kAbi[32] = {
    "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "s0", "s1", "a0",
    "a1", "a2", "a3", "a4", "a5", "a6", "a7", "s2", "s3", "s4", "s5",
    "s6", "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};

static void dump_regs(const RegisterFile& rf) {
    std::printf("Register file:\n");
    for (int i = 0; i < 32; i += 4) {
        for (int j = 0; j < 4; ++j) {
            int r = i + j;
            std::printf("  x%-2d %-4s = 0x%08x", r, kAbi[r], rf.read((uint8_t)r));
        }
        std::printf("\n");
    }
}

int main(int argc, char** argv) {
    std::string path;
    uint32_t base = 0;
    uint32_t sets = 16, ways = 2, block = 16;
    bool dump_mem = false;
    uint32_t mem_addr = 0, mem_len = 0;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--base" && i + 1 < argc) base = (uint32_t)std::stoul(argv[++i], nullptr, 0);
        else if (a == "--cache" && i + 3 < argc) {
            sets = (uint32_t)std::stoul(argv[++i]);
            ways = (uint32_t)std::stoul(argv[++i]);
            block = (uint32_t)std::stoul(argv[++i]);
        } else if (a == "--dump-mem" && i + 2 < argc) {
            dump_mem = true;
            mem_addr = (uint32_t)std::stoul(argv[++i], nullptr, 0);
            mem_len = (uint32_t)std::stoul(argv[++i], nullptr, 0);
        } else if (!a.empty() && a[0] != '-') {
            path = a;
        }
    }
    if (path.empty()) {
        std::fprintf(stderr, "usage: nanocore [--base N] [--cache sets ways block] "
                             "[--dump-mem addr len] program.s\n");
        return 1;
    }

    AssembledProgram prog;
    try {
        prog = assemble_file(path, base);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
    std::printf("NanoCore RV32I simulator\n");
    std::printf("Program: %s  (%zu instructions, entry 0x%08x)\n\n",
                path.c_str(), prog.image.size() / 4, prog.entry);

    // Single-cycle reference run.
    Memory mem_sc(1u << 20);
    Cache cache_sc(sets, ways, block);
    load_program(mem_sc, prog);
    SingleCycleCore sc(mem_sc, cache_sc);
    RunResult scr = sc.run(prog.entry);

    // Pipelined run (fresh memory/cache).
    Memory mem_pp(1u << 20);
    Cache cache_pp(sets, ways, block);
    load_program(mem_pp, prog);
    PipelinedCore pp(mem_pp, cache_pp);
    PipelineStats ps = pp.run(prog.entry);

    dump_regs(pp.regs());

    // Cross-check the two cores agree architecturally.
    bool agree = true;
    for (int r = 0; r < 32; ++r) {
        if (sc.regs().read((uint8_t)r) != pp.regs().read((uint8_t)r)) agree = false;
    }

    std::printf("\nExecution:\n");
    std::printf("  single-cycle : %llu instructions, %llu cycles\n",
                (unsigned long long)scr.instructions, (unsigned long long)scr.cycles);
    std::printf("  pipelined    : %llu instructions, %llu cycles (CPI %.3f)\n",
                (unsigned long long)ps.instructions, (unsigned long long)ps.cycles, ps.cpi());
    std::printf("  pipeline events: %llu load-use stalls, %llu branch-flush squashes\n",
                (unsigned long long)ps.stalls, (unsigned long long)ps.flushes);
    std::printf("  architectural agreement (single-cycle vs pipelined): %s\n",
                agree ? "OK" : "MISMATCH");

    const CacheStats& cs = cache_pp.stats();
    std::printf("\nData cache (%s):\n", cache_pp.config().c_str());
    std::printf("  accesses %llu, hits %llu, misses %llu, hit-rate %.1f%%\n",
                (unsigned long long)cs.accesses, (unsigned long long)cs.hits,
                (unsigned long long)cs.misses, 100.0 * cs.hit_rate());
    std::printf("  evictions %llu, write-backs %llu\n",
                (unsigned long long)cs.evictions, (unsigned long long)cs.writebacks);

    if (dump_mem) {
        std::printf("\nMemory dump [0x%08x .. 0x%08x):\n", mem_addr, mem_addr + mem_len);
        for (uint32_t a = mem_addr; a < mem_addr + mem_len; a += 4) {
            std::printf("  [0x%08x] = 0x%08x (%d)\n", a, mem_pp.read32(a),
                        (int)mem_pp.read32(a));
        }
    }
    return agree ? 0 : 2;
}
