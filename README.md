# NanoCore — RV32I CPU simulator with a 5-stage pipeline, caches and an assembler

[![CI](https://github.com/dariaiaiai/nanocore/actions/workflows/ci.yml/badge.svg)](https://github.com/dariaiaiai/nanocore/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](CMakeLists.txt)

NanoCore is a from-scratch **computer-architecture** project in C++17: an
**RV32I instruction-set simulator** with a cycle-accurate **5-stage pipeline**
(hazard detection + data forwarding), a configurable **cache / memory-hierarchy**
model, and a **two-pass assembler**. An optional Verilog ALU (verified with
Verilator) adds a digital-logic dimension.

## Overview

A CPU you can read the source of is the most legible computer-engineering
artifact, so NanoCore makes the core topics explicit and testable:
**instruction-set architecture**, a **pipeline** with **hazard detection and
forwarding**, a **memory hierarchy** (set-associative cache with hit/miss
statistics), and a **toolchain** (a two-pass assembler). It spans **Computer
Engineering** (architecture), **Systems & Technology Engineering** (low-level
systems programming) and **Coding** (clean, tested C++17). Everything is pure
software — it builds and tests in seconds in CI.

## System Architecture

```mermaid
flowchart LR
    IF[IF] --> ID[ID<br/>decode + hazard detect] --> EX[EX<br/>ALU + forwarding]
    EX --> MEM[MEM<br/>cache] --> WB[WB]
    EX -. branch resolve / squash .-> IF
    EX -. forward .-> EX
    ID -. load-use stall .-> IF
```

The single-cycle core is the architectural reference; the pipelined core is
cycle-accurate. Both run over the same `Memory` + `Cache`. Full pipeline
diagram, the **hazard table** and the forwarding rules are in
[`docs/architecture.md`](docs/architecture.md).

## Computer Engineering

The marquee proofs, each a named architecture topic with code behind it:

- **RV32I ISA** — decode + immediate generation for all six formats
  ([`src/isa/decode.cpp`](src/isa/decode.cpp)); ALU in
  [`src/cpu/alu.cpp`](src/cpu/alu.cpp).
- **5-stage pipeline with hazard detection + forwarding** —
  [`src/cpu/pipeline.cpp`](src/cpu/pipeline.cpp). The **forwarding unit**
  bypasses EX/MEM and MEM/WB results into EX; the **hazard unit** inserts a
  single load-use stall; branches resolve in EX and squash the shadow. The
  pipeline's architectural result is proven identical to the single-cycle core.
- **Cache / memory hierarchy** — [`src/memory/cache.cpp`](src/memory/cache.cpp),
  set-associative with LRU + write-back, reporting hit/miss/eviction stats.
- **Two-pass assembler** — [`src/assembler/`](src/assembler) (lexer → parser →
  symbol table → encoder).

## Memory Hierarchy

The configurable cache (`--cache <sets> <ways> <block>`) models a real
data cache: tags, validity, **LRU** replacement and **write-back /
write-allocate**, with hit-rate, eviction and write-back counters. Direct-mapped
is the `ways = 1` special case. Both cores drive it identically, so the
statistics are reproducible.

## Assembler & Toolchain

The two-pass assembler supports the RV32I base set plus common
pseudo-instructions (`li`, `mv`, `j`, `jr`, `ret`, `beqz`, `bnez`, `ble`, …),
ABI register names, labels and `.word` data. Pass 1 builds the symbol table and
sizes pseudo-expansions; pass 2 encodes and resolves PC-relative offsets.

## Digital Logic (Verilog / Verilator)

[`hdl/alu.v`](hdl/alu.v) is a combinational RV32I ALU and
[`hdl/regfile.v`](hdl/regfile.v) a 32×32 register file. The ALU is verified by a
Verilator C++ testbench ([`hdl/tb_alu.cpp`](hdl/tb_alu.cpp)) — a genuine
hardware-description-language / digital-logic artifact, simulated in software
(no FPGA). It runs in the *Digital Logic* CI workflow:

```bash
cd hdl && verilator --cc --exe --build -j 0 --top-module alu tb_alu.cpp alu.v
./obj_dir/Valu
```

## Build & Run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Assemble + run a program on both cores; dump regs, cycles and cache stats
./build/nanocore programs/fib.s
./build/nanocore --dump-mem 0x1000 24 programs/sort.s
./build/nanocore --cache 16 2 16 --dump-mem 0x1020 16 programs/matmul.s
```

## Testing

```bash
ctest --test-dir build --output-on-failure
```

Five GoogleTest suites: **test_alu** (every ALU op + branch predicates),
**test_decode** (encoding → fields/immediates for all formats), **test_assembler**
(exact encodings + assemble-and-run), **test_pipeline** (forwarding with zero
stalls, an exact load-use stall, branch-shadow squashing, and **pipeline ≡
single-cycle** on `fib`/`sort`/`matmul`), and **test_cache** (sequential/conflict
patterns, LRU eviction, write-back). CI builds with both gcc and clang.

## Results

`./build/nanocore programs/fib.s` (fib(10) = 55):

```
Execution:
  single-cycle : 69 instructions, 69 cycles
  pipelined    : 69 instructions, 96 cycles (CPI 1.391)
  pipeline events: 0 load-use stalls, 22 branch-flush squashes
  architectural agreement (single-cycle vs pipelined): OK
```

| Program | Result | Pipeline CPI | Pipeline events | Data-cache hit-rate |
|---|---|---:|---|---:|
| `fib.s` | fib(10) = 55 | 1.39 | 22 flush squashes | — |
| `sort.s` | array sorted ✓ | 1.50 | 15 load-use stalls | 96.0 % |
| `matmul.s` | C = [[19,22],[43,50]] ✓ | — | jal/ret calls | — |

In every case the pipelined core's registers, memory and cache statistics match
the single-cycle reference exactly — the CPI above 1.0 is the real cost of the
stalls and branch flushes a hazard-aware pipeline incurs.
