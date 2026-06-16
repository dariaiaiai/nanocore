// Verilator C++ testbench for the Verilog ALU.
// Drives operand/op combinations and checks the result against the expected
// RV32I semantics. Returns non-zero on any mismatch so CI fails on a bug.
#include <cstdint>
#include <cstdio>

#include "Valu.h"
#include "verilated.h"

static int failures = 0;

static void check(Valu* dut, uint32_t a, uint32_t b, int op, uint32_t expected,
                  const char* name) {
    dut->a = a;
    dut->b = b;
    dut->op = op;
    dut->eval();
    if (dut->y != expected) {
        std::printf("FAIL %-5s a=0x%08x b=0x%08x: got 0x%08x want 0x%08x\n", name, a, b,
                    (uint32_t)dut->y, expected);
        ++failures;
    }
}

int main(int argc, char** argv) {
    Verilated::commandArgs(argc, argv);
    Valu* dut = new Valu;

    check(dut, 5, 7, 0, 12, "ADD");
    check(dut, 5, 7, 1, (uint32_t)-2, "SUB");
    check(dut, 0xF0, 0x3C, 2, 0x30, "AND");
    check(dut, 0xF0, 0x0C, 3, 0xFC, "OR");
    check(dut, 0xFF, 0x0F, 4, 0xF0, "XOR");
    check(dut, 1, 4, 5, 16, "SLL");
    check(dut, 0x80000000u, 4, 6, 0x08000000u, "SRL");
    check(dut, 0x80000000u, 4, 7, 0xF8000000u, "SRA");
    check(dut, (uint32_t)-1, 1, 8, 1, "SLT");
    check(dut, (uint32_t)-1, 1, 9, 0, "SLTU");

    dut->final();
    delete dut;

    if (failures == 0) {
        std::printf("ALU testbench: all 10 checks passed\n");
    }
    return failures == 0 ? 0 : 1;
}
