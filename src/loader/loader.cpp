#include "loader/loader.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace nanocore {

uint32_t load_program(Memory& mem, const AssembledProgram& prog) {
    mem.load(prog.base, prog.image);
    return prog.entry;
}

AssembledProgram assemble_file(const std::string& path, uint32_t base) {
    std::ifstream f(path);
    if (!f) {
        throw std::runtime_error("cannot open assembly file: " + path);
    }
    std::stringstream ss;
    ss << f.rdbuf();
    return assemble(ss.str(), base);
}

}  // namespace nanocore
