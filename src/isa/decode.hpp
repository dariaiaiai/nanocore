// RV32I instruction decoder.
#pragma once

#include <cstdint>

#include "isa/instructions.hpp"

namespace nanocore {

// Decode a 32-bit RV32I word into its fields, immediate and operation.
Instruction decode(uint32_t word);

}  // namespace nanocore
