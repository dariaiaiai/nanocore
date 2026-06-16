# NanoCore Architecture

NanoCore is an RV32I instruction-set simulator built from scratch in C++17. It
provides two cores over a shared memory hierarchy: a single-cycle reference and
a cycle-accurate **5-stage pipeline** with hazard detection and forwarding. A
two-pass assembler turns RV32I assembly into machine code.

## Instruction set (RV32I)

| Format | Instructions | Immediate |
|---|---|---|
| R | add, sub, sll, slt, sltu, xor, srl, sra, or, and | — |
| I | addi, slti, sltiu, xori, ori, andi, slli, srli, srai, jalr, loads | sign-ext [11:0] |
| S | sb, sh, sw | sign-ext {[31:25],[11:7]} |
| B | beq, bne, blt, bge, bltu, bgeu | sign-ext, ×2 |
| U | lui, auipc | [31:12] |
| J | jal | sign-ext, ×2 |

Decoding and immediate generation live in [`src/isa/decode.cpp`](../src/isa/decode.cpp).

## Pipeline

```mermaid
flowchart LR
    IF[IF<br/>fetch] --> ID[ID<br/>decode + regread<br/>hazard detect]
    ID --> EX[EX<br/>ALU + branch<br/>forwarding]
    EX --> MEM[MEM<br/>data cache]
    MEM --> WB[WB<br/>register write]
    FWD[Forwarding unit] -.EX/MEM, MEM/WB.-> EX
    HZ[Hazard unit] -.load-use stall.-> ID
```

Stages are advanced once per cycle in [`src/cpu/pipeline.cpp`](../src/cpu/pipeline.cpp);
the register file is written in the first half of the cycle and read in the
second (split-phase), so a producer in WB feeds a consumer in ID with no bypass.

## Data hazards and how they are resolved

| Producer stage relative to consumer | Example | Resolution |
|---|---|---|
| EX/MEM → EX (ALU result, distance 1) | `add x1,..` then `sub x2,x1,..` | **Forward** EX/MEM ALU result into EX |
| MEM/WB → EX (distance 2) | `add x1,..` ; `nop` ; `sub x2,x1,..` | **Forward** MEM/WB result into EX |
| WB → ID (distance 3) | — | **Split-phase** register file (write-before-read) |
| Load → use (distance 1) | `lw x1,..` then `add x2,x1,..` | **Stall** one cycle, then forward MEM/WB |

The **forwarding (bypass) unit** selects each EX operand from, in priority
order: the EX/MEM latch (non-load ALU results), the MEM/WB latch, otherwise the
value read from the register file. The **hazard-detection unit** detects the
one case forwarding cannot cover -- a load feeding the immediately following
instruction -- and inserts a single bubble.

## Control hazards

Branches and jumps resolve in **EX**. On a taken transfer the two younger
instructions (in ID and IF) are squashed and the PC is redirected, giving a
fixed two-cycle penalty (no branch prediction). Squashed instructions never
reach MEM, so they never perturb memory or the cache.

## Memory hierarchy

[`src/memory/cache.cpp`](../src/memory/cache.cpp) models a configurable
**set-associative cache** (direct-mapped is `ways = 1`) with:

* LRU replacement, write-back + write-allocate;
* hit / miss / eviction / write-back accounting and hit-rate reporting.

The actual bytes live in [`Memory`](../src/memory/memory.cpp); the cache models
the hierarchy statistics for the data-access stream. Both cores drive the same
cache, so their statistics match exactly.

## Assembler & toolchain

A two-pass assembler ([`src/assembler/`](../src/assembler)):

1. **Pass 1** — lex → parse → build the symbol table (label → address),
   expanding pseudo-instructions (`li`, `mv`, `j`, `ret`, `beqz`, …) to size
   each line.
2. **Pass 2** — encode each instruction, resolving PC-relative branch/jump
   offsets and absolute immediates.

## Equivalence guarantee

The test-suite runs every sample program (`fib`, `sort`, `matmul`) on both cores
and asserts the pipeline's architectural state (registers + memory) and cache
statistics are **identical** to the single-cycle reference -- only the cycle
count (and CPI) differs, reflecting stalls and flushes.
