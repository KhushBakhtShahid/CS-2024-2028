#ifndef PING_TOKEN_H
#define PING_TOKEN_H

#include <string>

// Shared interface between Member 1 (lexer) and Member 2 (parser).
// Member 1 should include this file and create tokens with these fields.
struct Token {
    std::string type;    // e.g. KEYWORD, IDENTIFIER, INTEGER_LITERAL, OPERATOR
    std::string lexeme;  // exact source text
    int line = 1;
    int column = 1;      // optional, but useful for diagnostics

    Token() = default;
    Token(const std::string& t, const std::string& l, int ln = 1, int col = 1)
        : type(t), lexeme(l), line(ln), column(col) {}
};

#endif
