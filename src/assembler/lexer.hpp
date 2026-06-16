// Lexer for the NanoCore RV32I assembler.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nanocore {

enum class TokType {
    Ident,      // mnemonic, label reference, ABI/x register name
    Number,     // integer literal (value in `ival`)
    Directive,  // .text / .word / .globl ...
    Comma,
    LParen,
    RParen,
    Colon,
    Newline,
    End,
};

struct Token {
    TokType type;
    std::string text;
    int64_t ival = 0;
    int line = 0;
};

// Tokenize assembler source. Throws std::runtime_error on a bad character.
std::vector<Token> lex(const std::string& source);

}  // namespace nanocore
