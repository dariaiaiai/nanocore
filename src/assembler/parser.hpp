// Parser: tokens -> statements (labels, directives, instructions).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "assembler/lexer.hpp"

namespace nanocore {

struct Operand {
    enum Kind { Reg, Imm, Sym, Mem } kind = Imm;
    uint8_t reg = 0;     // register number (also base register for Mem)
    int32_t imm = 0;     // immediate, or offset for Mem
    std::string sym;     // symbol (label) reference
};

struct Statement {
    enum Kind { Label, Instr, Directive } kind = Instr;
    std::string name;            // label / mnemonic / directive name
    std::vector<Operand> ops;
    int line = 0;
};

// Resolve an ABI or x-name register to its number, or -1 if not a register.
int reg_number(const std::string& name);

// Parse a token stream into statements. Throws std::runtime_error on syntax error.
std::vector<Statement> parse(const std::vector<Token>& tokens);

}  // namespace nanocore
