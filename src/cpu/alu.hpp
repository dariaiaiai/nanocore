// Arithmetic-logic unit for RV32I.
#pragma once

#include <cstdint>

#include "isa/instructions.hpp"

namespace nanocore {

enum class AluOp { ADD, SUB, AND, OR, XOR, SLL, SRL, SRA, SLT, SLTU };

// Execute an ALU operation on two 32-bit operands.
uint32_t alu_execute(AluOp op, uint32_t a, uint32_t b);

// The ALU operation implied by a register/immediate arithmetic instruction.
AluOp alu_op_for(Op op);

// Evaluate a conditional-branch predicate (a <op> b).
bool branch_taken(Op op, uint32_t a, uint32_t b);

}  // namespace nanocore
