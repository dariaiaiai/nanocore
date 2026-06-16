// Program loader: assemble/flatten into Memory.
#pragma once

#include <cstdint>
#include <string>

#include "assembler/assembler.hpp"
#include "memory/memory.hpp"

namespace nanocore {

// Copy an assembled image into memory; returns the entry address.
uint32_t load_program(Memory& mem, const AssembledProgram& prog);

// Read an assembly file from disk and assemble it at `base`.
AssembledProgram assemble_file(const std::string& path, uint32_t base = 0);

}  // namespace nanocore
