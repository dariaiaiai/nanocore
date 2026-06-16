#include "assembler/parser.hpp"

#include <array>
#include <stdexcept>
#include <unordered_map>

namespace nanocore {

int reg_number(const std::string& name) {
    static const std::unordered_map<std::string, int> abi = {
        {"zero", 0}, {"ra", 1}, {"sp", 2}, {"gp", 3}, {"tp", 4},
        {"t0", 5}, {"t1", 6}, {"t2", 7}, {"s0", 8}, {"fp", 8}, {"s1", 9},
        {"a0", 10}, {"a1", 11}, {"a2", 12}, {"a3", 13}, {"a4", 14},
        {"a5", 15}, {"a6", 16}, {"a7", 17},
        {"s2", 18}, {"s3", 19}, {"s4", 20}, {"s5", 21}, {"s6", 22},
        {"s7", 23}, {"s8", 24}, {"s9", 25}, {"s10", 26}, {"s11", 27},
        {"t3", 28}, {"t4", 29}, {"t5", 30}, {"t6", 31},
    };
    auto it = abi.find(name);
    if (it != abi.end()) {
        return it->second;
    }
    if (name.size() >= 2 && name[0] == 'x') {
        bool digits = true;
        for (size_t i = 1; i < name.size(); ++i) {
            if (!std::isdigit((unsigned char)name[i])) { digits = false; break; }
        }
        if (digits) {
            int v = std::stoi(name.substr(1));
            if (v >= 0 && v < 32) return v;
        }
    }
    return -1;
}

namespace {
class Parser {
public:
    explicit Parser(const std::vector<Token>& toks) : t_(toks) {}

    std::vector<Statement> run() {
        std::vector<Statement> stmts;
        while (peek().type != TokType::End) {
            if (peek().type == TokType::Newline) { ++pos_; continue; }
            parse_line(stmts);
        }
        return stmts;
    }

private:
    const Token& peek() const { return t_[pos_]; }
    const Token& next() { return t_[pos_++]; }
    [[noreturn]] void fail(const std::string& m) {
        throw std::runtime_error("parse error: " + m + " on line " +
                                 std::to_string(peek().line));
    }

    void parse_line(std::vector<Statement>& stmts) {
        const Token& tok = peek();
        if (tok.type == TokType::Directive) {
            Statement s;
            s.kind = Statement::Directive;
            s.name = next().text;
            s.line = tok.line;
            parse_operands(s);
            stmts.push_back(std::move(s));
            return;
        }
        if (tok.type == TokType::Ident) {
            // label?  IDENT ':'
            if (t_[pos_ + 1].type == TokType::Colon) {
                Statement s;
                s.kind = Statement::Label;
                s.name = next().text;  // ident
                next();                // ':'
                stmts.push_back(std::move(s));
                return;
            }
            Statement s;
            s.kind = Statement::Instr;
            s.name = next().text;
            s.line = tok.line;
            parse_operands(s);
            stmts.push_back(std::move(s));
            return;
        }
        fail("unexpected token '" + tok.text + "'");
    }

    void parse_operands(Statement& s) {
        bool first = true;
        while (peek().type != TokType::Newline && peek().type != TokType::End) {
            if (!first) {
                if (peek().type != TokType::Comma) fail("expected ','");
                next();
            }
            first = false;
            s.ops.push_back(parse_operand());
        }
    }

    Operand parse_operand() {
        const Token& tok = peek();
        if (tok.type == TokType::Number) {
            next();
            // memory form: imm '(' reg ')'
            if (peek().type == TokType::LParen) {
                next();
                Operand op;
                op.kind = Operand::Mem;
                op.imm = static_cast<int32_t>(tok.ival);
                op.reg = expect_reg();
                if (peek().type != TokType::RParen) fail("expected ')'");
                next();
                return op;
            }
            Operand op;
            op.kind = Operand::Imm;
            op.imm = static_cast<int32_t>(tok.ival);
            return op;
        }
        if (tok.type == TokType::Ident) {
            int r = reg_number(tok.text);
            if (r >= 0) {
                next();
                Operand op;
                op.kind = Operand::Reg;
                op.reg = static_cast<uint8_t>(r);
                return op;
            }
            // symbol reference (branch/jump target or data label)
            next();
            Operand op;
            op.kind = Operand::Sym;
            op.sym = tok.text;
            return op;
        }
        fail("unexpected operand '" + tok.text + "'");
    }

    uint8_t expect_reg() {
        if (peek().type != TokType::Ident) fail("expected register");
        int r = reg_number(peek().text);
        if (r < 0) fail("'" + peek().text + "' is not a register");
        next();
        return static_cast<uint8_t>(r);
    }

    const std::vector<Token>& t_;
    size_t pos_ = 0;
};
}  // namespace

std::vector<Statement> parse(const std::vector<Token>& tokens) {
    Parser p(tokens);
    return p.run();
}

}  // namespace nanocore
