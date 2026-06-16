#include "assembler/lexer.hpp"

#include <cctype>
#include <stdexcept>

namespace nanocore {

static bool ident_start(char c) { return std::isalpha((unsigned char)c) || c == '_' || c == '.'; }
static bool ident_char(char c) { return std::isalnum((unsigned char)c) || c == '_' || c == '.'; }

std::vector<Token> lex(const std::string& source) {
    std::vector<Token> out;
    int line = 1;
    size_t i = 0;
    const size_t n = source.size();

    while (i < n) {
        char c = source[i];
        if (c == '\n') {
            out.push_back({TokType::Newline, "\\n", 0, line});
            ++line;
            ++i;
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\r') {
            ++i;
            continue;
        }
        if (c == '#' || (c == '/' && i + 1 < n && source[i + 1] == '/')) {
            while (i < n && source[i] != '\n') {
                ++i;  // comment to end of line
            }
            continue;
        }
        if (c == ',') { out.push_back({TokType::Comma, ",", 0, line}); ++i; continue; }
        if (c == '(') { out.push_back({TokType::LParen, "(", 0, line}); ++i; continue; }
        if (c == ')') { out.push_back({TokType::RParen, ")", 0, line}); ++i; continue; }
        if (c == ':') { out.push_back({TokType::Colon, ":", 0, line}); ++i; continue; }

        // number (optionally signed, decimal or 0x hex)
        if (std::isdigit((unsigned char)c) ||
            (c == '-' && i + 1 < n && std::isdigit((unsigned char)source[i + 1]))) {
            size_t start = i;
            if (c == '-') ++i;
            int base = 10;
            if (i + 1 < n && source[i] == '0' && (source[i + 1] == 'x' || source[i + 1] == 'X')) {
                base = 16;
                i += 2;
                while (i < n && std::isxdigit((unsigned char)source[i])) ++i;
            } else {
                while (i < n && std::isdigit((unsigned char)source[i])) ++i;
            }
            std::string text = source.substr(start, i - start);
            int64_t val = std::stoll(text, nullptr, base);
            out.push_back({TokType::Number, text, val, line});
            continue;
        }

        if (ident_start(c)) {
            size_t start = i;
            while (i < n && ident_char(source[i])) ++i;
            std::string text = source.substr(start, i - start);
            TokType t = (text[0] == '.') ? TokType::Directive : TokType::Ident;
            out.push_back({t, text, 0, line});
            continue;
        }

        throw std::runtime_error("lex error: unexpected character '" + std::string(1, c) +
                                 "' on line " + std::to_string(line));
    }
    out.push_back({TokType::Newline, "\\n", 0, line});
    out.push_back({TokType::End, "", 0, line});
    return out;
}

}  // namespace nanocore
