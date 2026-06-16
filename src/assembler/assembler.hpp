// Two-pass RV32I assembler: source text -> machine-code image + symbol table.
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace nanocore {

struct AssembledProgram {
    uint32_t base = 0;                                   // load address
    uint32_t entry = 0;                                  // first instruction
    std::vector<uint8_t> image;                          // little-endian bytes
    std::unordered_map<std::string, uint32_t> symbols;   // label -> address

    std::vector<uint32_t> words() const;                 // image as 32-bit words
};

// Assemble source at load address `base`. Throws std::runtime_error on error.
AssembledProgram assemble(const std::string& source, uint32_t base = 0);

}  // namespace nanocore
