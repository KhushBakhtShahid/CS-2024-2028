
#include "lexer.h"

#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>

using namespace std;

// ============================================
// GLOBAL VARIABLES
// ============================================

Token tokens[MAX_TOKENS];
LexicalError errors[MAX_ERRORS];

int tokenCount = 0;
int errorCount = 0;

string source;

int position = 0;
int lineNumber = 1;
int columnNumber = 1;

// ============================================
// CHARACTER FUNCTIONS
// ============================================

char currentChar() {
    if (position >= (int)source.length())
        return '\0';

    return source[position];
}

char peekChar() {
    if (position + 1 >= (int)source.length())
        return '\0';

    return source[position + 1];
}

void advance() {
    if (position >= (int)source.length())
        return;

    if (source[position] == '\n') {
        lineNumber++;
        columnNumber = 1;
    }
    else {
        columnNumber++;
    }

    position++;
}

// ============================================
// TOKEN AND ERROR FUNCTIONS
// ============================================

void addError(string message, int errorLine, int errorColumn);

void addToken(string type, string lexeme,
              int tokenLine, int tokenColumn) {

    if (tokenCount < MAX_TOKENS) {
        tokens[tokenCount].type = type;
        tokens[tokenCount].lexeme = lexeme;
        tokens[tokenCount].line = tokenLine;
        tokens[tokenCount].column = tokenColumn;
        tokenCount++;
    }
    else {
        static bool overflowReported = false;
        if (!overflowReported) {
            overflowReported = true;
            addError("Token limit of 10000 exceeded. The remaining source code was not tokenized.",
                     tokenLine, tokenColumn);
        }
    }
}

void addError(string message, int errorLine, int errorColumn) {

    if (errorCount < MAX_ERRORS) {
        errors[errorCount].message = message;
        errors[errorCount].line = errorLine;
        errors[errorCount].column = errorColumn;
        errorCount++;
    }
}

// ============================================
// CHARACTER VALIDATION
// ============================================

bool isLetter(char c) {
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z');
}

bool isDigit(char c) {
    return c >= '0' && c <= '9';
}

bool isIdentifierPart(char c) {
    return isLetter(c) || isDigit(c) || c == '_';
}

// ============================================
// KEYWORD RECOGNITION
// ============================================

string getKeywordType(string word) {

    if (word == "connect") return "CONNECT";
    if (word == "disconnect") return "DISCONNECT";
    if (word == "network") return "NETWORK";
    if (word == "packet") return "PACKET";
    if (word == "update") return "UPDATE";
    if (word == "to") return "TO";
    if (word == "route") return "ROUTE";
    if (word == "fallback") return "FALLBACK";
    if (word == "transmit") return "TRANSMIT";
    if (word == "channel") return "CHANNEL";
    if (word == "send") return "SEND";
    if (word == "respond") return "RESPOND";
    if (word == "receive") return "RECEIVE";
    if (word == "broadcast") return "BROADCAST";
    if (word == "byte") return "BYTE";
    if (word == "decimal") return "DECIMAL";
    if (word == "message") return "MESSAGE";
    if (word == "glyph") return "GLYPH";
    if (word == "signal") return "SIGNAL";
    if (word == "void") return "VOID";

    if (word == "true" || word == "false")
        return "BOOLEAN_LITERAL";

    return "IDENTIFIER";
}

// ============================================
// SPACES AND COMMENTS
// ============================================

void skipSpacesAndComments() {

    while (currentChar() != '\0') {

        if (currentChar() == ' ' ||
            currentChar() == '\t' ||
            currentChar() == '\r' ||
            currentChar() == '\n') {

            advance();
        }

        else if (currentChar() == '/' && peekChar() == '/') {

            while (currentChar() != '\0' &&
                   currentChar() != '\n') {
                advance();
            }
        }

        else {
            break;
        }
    }
}

// ============================================
// WORD SCANNER
// ============================================

void scanWord() {

    int start = position;
    int startLine = lineNumber;
    int startColumn = columnNumber;

    while (isIdentifierPart(currentChar()))
        advance();

    string word = source.substr(start, position - start);

    if (word[0] < 'a' || word[0] > 'z') {

        addError("Identifier '" + word +
                 "' must start with a lowercase letter.",
                 startLine, startColumn);
        return;
    }

    if (word.length() > 20) {

        addError("Identifier '" + word +
                 "' exceeds 20 characters.",
                 startLine, startColumn);
        return;
    }

    addToken(getKeywordType(word), word,
             startLine, startColumn);
}

// ============================================
// NUMBER SCANNER
// ============================================

void scanNumber() {

    int start = position;
    int startLine = lineNumber;
    int startColumn = columnNumber;

    while (isDigit(currentChar()))
        advance();

    bool decimal = false;

    if (currentChar() == '.' && isDigit(peekChar())) {

        decimal = true;
        advance();

        while (isDigit(currentChar()))
            advance();
    }

    if (isLetter(currentChar()) || currentChar() == '_') {

        while (isIdentifierPart(currentChar()))
            advance();

        string bad = source.substr(start, position - start);

        addError("Invalid number or identifier '" + bad + "'.",
                 startLine, startColumn);
        return;
    }

    string number = source.substr(start, position - start);

    int integerPartLength = 0;

    while (integerPartLength < (int)number.length() &&
           isDigit(number[integerPartLength])) {

        integerPartLength++;
    }

    if (integerPartLength > 1 && number[0] == '0') {

        addError("Leading zeros are not allowed in number '" +
                 number + "'.",
                 startLine, startColumn);
        return;
    }

    if (decimal) {
        addToken("DECIMAL_LITERAL", number,
                 startLine, startColumn);
    }
    else {
        addToken("INTEGER_LITERAL", number,
                 startLine, startColumn);
    }
}

// ============================================
// ESCAPE VALIDATION
// ============================================

bool validEscape(char c) {

    return c == 'n' || c == 't' || c == 'r' ||
           c == '"' || c == '\'' || c == '\\';
}

// ============================================
// STRING SCANNER
// ============================================

void scanString() {

    int start = position;
    int startLine = lineNumber;
    int startColumn = columnNumber;

    bool valid = true;
    bool closed = false;

    advance();

    while (currentChar() != '\0') {

        if (currentChar() == '"') {
            advance();
            closed = true;
            break;
        }

        if (currentChar() == '\n' || currentChar() == '\r') {

            addError("String literal cannot contain a raw line break.",
                     startLine, startColumn);
            return;
        }

        if (currentChar() == '\\') {

            advance();

            if (currentChar() == '\0')
                break;

            if (!validEscape(currentChar())) {

                addError("Invalid escape sequence in string literal.",
                         lineNumber, columnNumber);

                valid = false;
            }

            advance();
        }

        else {
            advance();
        }
    }

    if (!closed) {

        addError("Unterminated string literal.",
                 startLine, startColumn);
        return;
    }

    if (valid) {

        addToken("STRING_LITERAL",
                 source.substr(start, position - start),
                 startLine, startColumn);
    }
}

// ============================================
// CHARACTER SCANNER
// ============================================

void scanCharacter() {

    int start = position;
    int startLine = lineNumber;
    int startColumn = columnNumber;

    int count = 0;
    bool valid = true;
    bool closed = false;

    advance();

    while (currentChar() != '\0') {

        if (currentChar() == '\'') {

            advance();
            closed = true;
            break;
        }

        if (currentChar() == '\n' || currentChar() == '\r') {

            addError("Unterminated character literal.",
                     startLine, startColumn);
            return;
        }

        if (currentChar() == '\\') {

            advance();

            if (currentChar() == '\0')
                break;

            if (!validEscape(currentChar())) {

                addError("Invalid escape sequence in character literal.",
                         lineNumber, columnNumber);

                valid = false;
            }

            count++;
            advance();
        }

        else {
            count++;
            advance();
        }
    }

    if (!closed) {

        addError("Unterminated character literal.",
                 startLine, startColumn);
        return;
    }

    if (count != 1) {

        addError("A glyph literal must contain exactly one character.",
                 startLine, startColumn);
        return;
    }

    if (valid) {

        addToken("CHAR_LITERAL",
                 source.substr(start, position - start),
                 startLine, startColumn);
    }
}

// ============================================
// SYMBOL SCANNER
// ============================================

void scanSymbol() {

    int startLine = lineNumber;
    int startColumn = columnNumber;

    char c = currentChar();
    char n = peekChar();

    if (c == '=' && n == '=') {
        advance(); advance();
        addToken("EQUAL", "==", startLine, startColumn);
        return;
    }

    if (c == '!' && n == '=') {
        advance(); advance();
        addToken("NOT_EQUAL", "!=", startLine, startColumn);
        return;
    }

    if (c == '<' && n == '=') {
        advance(); advance();
        addToken("LESS_EQUAL", "<=", startLine, startColumn);
        return;
    }

    if (c == '>' && n == '=') {
        advance(); advance();
        addToken("GREATER_EQUAL", ">=", startLine, startColumn);
        return;
    }

    if (c == '&' && n == '&') {
        advance(); advance();
        addToken("AND", "&&", startLine, startColumn);
        return;
    }

    if (c == '|' && n == '|') {
        advance(); advance();
        addToken("OR", "||", startLine, startColumn);
        return;
    }

    advance();

    if (c == '+') addToken("PLUS", "+", startLine, startColumn);
    else if (c == '-') addToken("MINUS", "-", startLine, startColumn);
    else if (c == '*') addToken("MULTIPLY", "*", startLine, startColumn);
    else if (c == '/') addToken("DIVIDE", "/", startLine, startColumn);
    else if (c == '%') addToken("MODULUS", "%", startLine, startColumn);
    else if (c == '<') addToken("LESS", "<", startLine, startColumn);
    else if (c == '>') addToken("GREATER", ">", startLine, startColumn);
    else if (c == '!') addToken("NOT", "!", startLine, startColumn);
    else if (c == '=') addToken("ASSIGN", "=", startLine, startColumn);
    else if (c == '(') addToken("LEFT_PAREN", "(", startLine, startColumn);
    else if (c == ')') addToken("RIGHT_PAREN", ")", startLine, startColumn);
    else if (c == '{') addToken("LEFT_BRACE", "{", startLine, startColumn);
    else if (c == '}') addToken("RIGHT_BRACE", "}", startLine, startColumn);
    else if (c == ',') addToken("COMMA", ",", startLine, startColumn);
    else if (c == '.') addToken("DOT", ".", startLine, startColumn);

    else if (c == '&' || c == '|') {

        addError("Use '&&' for AND and '||' for OR.",
                 startLine, startColumn);
    }

    else {

        addError(string("Invalid character '") + c + "'.",
                 startLine, startColumn);
    }
}

// ============================================
// RUN LEXER
// ============================================

void runLexer() {

    while (currentChar() != '\0') {

        skipSpacesAndComments();

        if (currentChar() == '\0')
            break;

        char c = currentChar();

        if (isLetter(c) || c == '_')
            scanWord();

        else if (isDigit(c))
            scanNumber();

        else if (c == '"')
            scanString();

        else if (c == '\'')
            scanCharacter();

        else
            scanSymbol();
    }

    addToken("EOF", "EOF", lineNumber, columnNumber);
}

// ============================================
// WRITE LEXER OUTPUT
// ============================================

void writeOutput(ofstream& out) {

    out << "================ PING LEXER ================\n\n";

    out << "TOKEN LIST\n";

    out << left << setw(22) << "TOKEN TYPE"
        << setw(25) << "LEXEME"
        << setw(10) << "LINE"
        << "COLUMN\n";

    out << "------------------------------------------------------------\n";

    for (int i = 0; i < tokenCount; i++) {

        out << left << setw(22) << tokens[i].type
            << setw(25) << tokens[i].lexeme
            << setw(10) << tokens[i].line
            << tokens[i].column << "\n";
    }

    out << "\n================ ERROR REPORT ================\n";

    if (errorCount == 0) {

        out << "No lexical errors found.\n";
        out << "LEXICAL ANALYSIS SUCCESSFUL\n";
    }

    else {

        for (int i = 0; i < errorCount; i++) {

            out << "[PLEX-" << right << setfill('0') << setw(3)
                << (i + 1) << setfill(' ')
                << "] Line " << errors[i].line
                << ", Column " << errors[i].column << "\n";

            out << errors[i].message << "\n\n";
        }

        out << "Total Lexical Errors: " << errorCount << "\n";
        if (errorCount >= MAX_ERRORS) {
            out << "Note: error limit reached; further errors were not recorded.\n";
        }
        out << "LEXICAL ANALYSIS FAILED\n";
    }
}
