#ifndef PING_PARSER_H
#define PING_PARSER_H

#include "token.h"
#include <memory>
#include <string>
#include <vector>
#include <ostream>

struct SyntaxError {
    std::string code;
    std::string message;
    int line;
    int column;
};

struct ASTNode {
    std::string kind;
    std::string value;
    int line;
    std::vector<std::shared_ptr<ASTNode>> children;

    ASTNode(const std::string& k, const std::string& v = "", int ln = 1)
        : kind(k), value(v), line(ln) {}
};

class Parser {
public:
    explicit Parser(const std::vector<Token>& inputTokens);

    // Returns nullptr if parsing fails. Errors remain available through getErrors().
    std::shared_ptr<ASTNode> parseProgram();

    const std::vector<SyntaxError>& getErrors() const;
    bool hasErrors() const;
    void printAST(const std::shared_ptr<ASTNode>& root, std::ostream& out) const;

private:
    std::vector<Token> tokens;
    std::size_t current;
    std::vector<SyntaxError> errors;

    const Token& peek(std::size_t offset = 0) const;
    bool isAtEnd() const;
    bool check(const std::string& lexeme) const;
    bool match(const std::string& lexeme);
    bool matchAny(const std::vector<std::string>& lexemes);
    Token advance();
    Token consume(const std::string& lexeme, const std::string& message,
                  const std::string& code = "SYN006");
    void report(const std::string& code, const std::string& message,
                int line = -1, int column = -1);
    void synchronize();
    void synchronizeTo(const std::vector<std::string>& stops);

    bool isDataType(const std::string& word) const;
    bool isReturnType(const std::string& word) const;
    bool isIdentifierToken(const Token& token) const;
    bool isLiteralToken(const Token& token) const;

    std::shared_ptr<ASTNode> parseDeclaration();
    std::shared_ptr<ASTNode> parseFunction();
    std::shared_ptr<ASTNode> parseStatement();
    std::shared_ptr<ASTNode> parseBlock(const std::string& blockName = "Block");
    std::shared_ptr<ASTNode> parseAssignment();
    std::shared_ptr<ASTNode> parseInput();
    std::shared_ptr<ASTNode> parseOutput();
    std::shared_ptr<ASTNode> parseConditional();
    std::shared_ptr<ASTNode> parseLoop();
    std::shared_ptr<ASTNode> parseRespond();
    std::shared_ptr<ASTNode> parseCallStatement();
    std::shared_ptr<ASTNode> parseFunctionCall();

    // Expression precedence, from lowest to highest.
    std::shared_ptr<ASTNode> parseExpression();
    std::shared_ptr<ASTNode> parseLogicalOr();
    std::shared_ptr<ASTNode> parseLogicalAnd();
    std::shared_ptr<ASTNode> parseEquality();
    std::shared_ptr<ASTNode> parseRelational();
    std::shared_ptr<ASTNode> parseAdditive();
    std::shared_ptr<ASTNode> parseMultiplicative();
    std::shared_ptr<ASTNode> parseUnary();
    std::shared_ptr<ASTNode> parsePrimary();

    std::shared_ptr<ASTNode> makeNode(const std::string& kind,
                                      const std::string& value = "",
                                      int line = -1) const;
    bool isExpressionStart(const Token& token) const;
};

#endif
