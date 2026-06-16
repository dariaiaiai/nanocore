#include "assembler/assembler.hpp"

#include <stdexcept>

#include "assembler/lexer.hpp"
#include "assembler/parser.hpp"

namespace nanocore {

namespace {

struct Canon {
    std::string mn;
    std::vector<Operand> ops;
};

[[noreturn]] static void err(const std::string& m, int line) {
    throw std::runtime_error("assemble error: " + m + " (line " + std::to_string(line) + ")");
}

static bool fits_imm12(int32_t v) { return v >= -2048 && v <= 2047; }

static Operand reg(uint8_t r) { Operand o; o.kind = Operand::Reg; o.reg = r; return o; }
static Operand imm(int32_t v) { Operand o; o.kind = Operand::Imm; o.imm = v; return o; }

// Expand pseudo-instructions into one or more canonical base instructions.
static std::vector<Canon> expand(const Statement& s) {
    const std::string& m = s.name;
    const auto& o = s.ops;
    if (m == "nop") return {{"addi", {reg(0), reg(0), imm(0)}}};
    if (m == "mv") return {{"addi", {o.at(0), o.at(1), imm(0)}}};
    if (m == "not") return {{"xori", {o.at(0), o.at(1), imm(-1)}}};
    if (m == "neg") return {{"sub", {o.at(0), reg(0), o.at(1)}}};
    if (m == "j") return {{"jal", {reg(0), o.at(0)}}};
    if (m == "jr") return {{"jalr", {reg(0), o.at(0), imm(0)}}};
    if (m == "ret") return {{"jalr", {reg(0), reg(1), imm(0)}}};
    if (m == "beqz") return {{"beq", {o.at(0), reg(0), o.at(1)}}};
    if (m == "bnez") return {{"bne", {o.at(0), reg(0), o.at(1)}}};
    if (m == "blez") return {{"bge", {reg(0), o.at(0), o.at(1)}}};
    if (m == "bgez") return {{"bge", {o.at(0), reg(0), o.at(1)}}};
    if (m == "bgt") return {{"blt", {o.at(1), o.at(0), o.at(2)}}};
    if (m == "ble") return {{"bge", {o.at(1), o.at(0), o.at(2)}}};
    if (m == "li") {
        int32_t v = o.at(1).imm;
        if (fits_imm12(v)) {
            return {{"addi", {o.at(0), reg(0), imm(v)}}};
        }
        int32_t hi = (v + 0x800) >> 12;
        int32_t lo = v - (hi << 12);
        return {{"lui", {o.at(0), imm(hi)}}, {"addi", {o.at(0), o.at(0), imm(lo)}}};
    }
    return {{m, o}};  // already a base instruction
}

struct Enc {
    enum Fmt { R, I, ISH, IL, S, B, U, J, SYS } fmt;
    uint32_t opcode, f3, f7;
};

static const std::unordered_map<std::string, Enc>& table() {
    static const std::unordered_map<std::string, Enc> t = {
        {"add", {Enc::R, 0x33, 0x0, 0x00}}, {"sub", {Enc::R, 0x33, 0x0, 0x20}},
        {"sll", {Enc::R, 0x33, 0x1, 0x00}}, {"slt", {Enc::R, 0x33, 0x2, 0x00}},
        {"sltu", {Enc::R, 0x33, 0x3, 0x00}}, {"xor", {Enc::R, 0x33, 0x4, 0x00}},
        {"srl", {Enc::R, 0x33, 0x5, 0x00}}, {"sra", {Enc::R, 0x33, 0x5, 0x20}},
        {"or", {Enc::R, 0x33, 0x6, 0x00}}, {"and", {Enc::R, 0x33, 0x7, 0x00}},
        {"addi", {Enc::I, 0x13, 0x0, 0}}, {"slti", {Enc::I, 0x13, 0x2, 0}},
        {"sltiu", {Enc::I, 0x13, 0x3, 0}}, {"xori", {Enc::I, 0x13, 0x4, 0}},
        {"ori", {Enc::I, 0x13, 0x6, 0}}, {"andi", {Enc::I, 0x13, 0x7, 0}},
        {"slli", {Enc::ISH, 0x13, 0x1, 0x00}}, {"srli", {Enc::ISH, 0x13, 0x5, 0x00}},
        {"srai", {Enc::ISH, 0x13, 0x5, 0x20}},
        {"lb", {Enc::IL, 0x03, 0x0, 0}}, {"lh", {Enc::IL, 0x03, 0x1, 0}},
        {"lw", {Enc::IL, 0x03, 0x2, 0}}, {"lbu", {Enc::IL, 0x03, 0x4, 0}},
        {"lhu", {Enc::IL, 0x03, 0x5, 0}}, {"jalr", {Enc::I, 0x67, 0x0, 0}},
        {"sb", {Enc::S, 0x23, 0x0, 0}}, {"sh", {Enc::S, 0x23, 0x1, 0}},
        {"sw", {Enc::S, 0x23, 0x2, 0}},
        {"beq", {Enc::B, 0x63, 0x0, 0}}, {"bne", {Enc::B, 0x63, 0x1, 0}},
        {"blt", {Enc::B, 0x63, 0x4, 0}}, {"bge", {Enc::B, 0x63, 0x5, 0}},
        {"bltu", {Enc::B, 0x63, 0x6, 0}}, {"bgeu", {Enc::B, 0x63, 0x7, 0}},
        {"lui", {Enc::U, 0x37, 0, 0}}, {"auipc", {Enc::U, 0x17, 0, 0}},
        {"jal", {Enc::J, 0x6F, 0, 0}},
        {"ecall", {Enc::SYS, 0x73, 0, 0}}, {"ebreak", {Enc::SYS, 0x73, 0, 0}},
    };
    return t;
}

static uint32_t want_reg(const Operand& o, int line) {
    if (o.kind != Operand::Reg) err("expected register operand", line);
    return o.reg;
}

static uint32_t encode(const Canon& c, uint32_t addr,
                       const std::unordered_map<std::string, uint32_t>& syms, int line) {
    auto it = table().find(c.mn);
    if (it == table().end()) err("unknown instruction '" + c.mn + "'", line);
    const Enc& e = it->second;
    const auto& o = c.ops;

    auto sym_target = [&](const Operand& op) -> int32_t {
        if (op.kind == Operand::Sym) {
            auto s = syms.find(op.sym);
            if (s == syms.end()) err("undefined label '" + op.sym + "'", line);
            return static_cast<int32_t>(s->second) - static_cast<int32_t>(addr);
        }
        if (op.kind == Operand::Imm) return op.imm;
        err("expected label or immediate", line);
    };

    switch (e.fmt) {
        case Enc::R: {
            uint32_t rd = want_reg(o.at(0), line), rs1 = want_reg(o.at(1), line),
                     rs2 = want_reg(o.at(2), line);
            return (e.f7 << 25) | (rs2 << 20) | (rs1 << 15) | (e.f3 << 12) | (rd << 7) | e.opcode;
        }
        case Enc::I: {
            uint32_t rd = want_reg(o.at(0), line), rs1 = want_reg(o.at(1), line);
            int32_t im = o.at(2).imm;
            return ((static_cast<uint32_t>(im) & 0xFFF) << 20) | (rs1 << 15) |
                   (e.f3 << 12) | (rd << 7) | e.opcode;
        }
        case Enc::ISH: {
            uint32_t rd = want_reg(o.at(0), line), rs1 = want_reg(o.at(1), line);
            uint32_t shamt = static_cast<uint32_t>(o.at(2).imm) & 0x1F;
            return (e.f7 << 25) | (shamt << 20) | (rs1 << 15) | (e.f3 << 12) |
                   (rd << 7) | e.opcode;
        }
        case Enc::IL: {  // load: rd, off(base)
            uint32_t rd = want_reg(o.at(0), line);
            if (o.at(1).kind != Operand::Mem) err("expected offset(base)", line);
            uint32_t rs1 = o.at(1).reg;
            int32_t im = o.at(1).imm;
            return ((static_cast<uint32_t>(im) & 0xFFF) << 20) | (rs1 << 15) |
                   (e.f3 << 12) | (rd << 7) | e.opcode;
        }
        case Enc::S: {  // store: rs2, off(base)
            uint32_t rs2 = want_reg(o.at(0), line);
            if (o.at(1).kind != Operand::Mem) err("expected offset(base)", line);
            uint32_t rs1 = o.at(1).reg;
            uint32_t im = static_cast<uint32_t>(o.at(1).imm) & 0xFFF;
            return ((im >> 5) << 25) | (rs2 << 20) | (rs1 << 15) | (e.f3 << 12) |
                   ((im & 0x1F) << 7) | e.opcode;
        }
        case Enc::B: {  // rs1, rs2, label
            uint32_t rs1 = want_reg(o.at(0), line), rs2 = want_reg(o.at(1), line);
            uint32_t im = static_cast<uint32_t>(sym_target(o.at(2)));
            return (((im >> 12) & 1) << 31) | (((im >> 5) & 0x3F) << 25) | (rs2 << 20) |
                   (rs1 << 15) | (e.f3 << 12) | (((im >> 1) & 0xF) << 8) |
                   (((im >> 11) & 1) << 7) | e.opcode;
        }
        case Enc::U: {  // rd, imm20
            uint32_t rd = want_reg(o.at(0), line);
            uint32_t im = static_cast<uint32_t>(o.at(1).imm) & 0xFFFFF;
            return (im << 12) | (rd << 7) | e.opcode;
        }
        case Enc::J: {  // rd, label
            uint32_t rd = want_reg(o.at(0), line);
            uint32_t im = static_cast<uint32_t>(sym_target(o.at(1)));
            return (((im >> 20) & 1) << 31) | (((im >> 1) & 0x3FF) << 21) |
                   (((im >> 11) & 1) << 20) | (((im >> 12) & 0xFF) << 12) |
                   (rd << 7) | e.opcode;
        }
        case Enc::SYS:
            return (c.mn == "ebreak" ? 0x00100073u : 0x00000073u);
    }
    err("unreachable", line);
}

}  // namespace

std::vector<uint32_t> AssembledProgram::words() const {
    std::vector<uint32_t> w(image.size() / 4);
    for (size_t i = 0; i < w.size(); ++i) {
        w[i] = image[4 * i] | (image[4 * i + 1] << 8) | (image[4 * i + 2] << 16) |
               (static_cast<uint32_t>(image[4 * i + 3]) << 24);
    }
    return w;
}

AssembledProgram assemble(const std::string& source, uint32_t base) {
    const std::vector<Statement> stmts = parse(lex(source));
    AssembledProgram prog;
    prog.base = base;
    prog.entry = base;

    // Pass 1: assign addresses to labels.
    uint32_t addr = base;
    for (const auto& s : stmts) {
        if (s.kind == Statement::Label) {
            prog.symbols[s.name] = addr;
        } else if (s.kind == Statement::Instr) {
            addr += 4 * static_cast<uint32_t>(expand(s).size());
        } else if (s.kind == Statement::Directive) {
            if (s.name == ".word") {
                addr += 4 * static_cast<uint32_t>(s.ops.size());
            }
            // .text/.globl/.align ignored for sizing
        }
    }

    // Pass 2: emit machine code.
    addr = base;
    auto emit = [&](uint32_t word) {
        prog.image.push_back(word & 0xFF);
        prog.image.push_back((word >> 8) & 0xFF);
        prog.image.push_back((word >> 16) & 0xFF);
        prog.image.push_back((word >> 24) & 0xFF);
        addr += 4;
    };
    for (const auto& s : stmts) {
        if (s.kind == Statement::Instr) {
            for (const auto& c : expand(s)) {
                emit(encode(c, addr, prog.symbols, s.line));
            }
        } else if (s.kind == Statement::Directive && s.name == ".word") {
            for (const auto& op : s.ops) {
                emit(static_cast<uint32_t>(op.imm));
            }
        }
    }
    return prog;
}

}  // namespace nanocore
