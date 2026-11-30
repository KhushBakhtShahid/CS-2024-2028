#include "parser.h"
#include <iostream>
#include <algorithm>
#include <cctype>

Parser::Parser(const std::vector<Token>& inputTokens)
    : tokens(inputTokens), current(0) {
    // An explicit EOF token is optional. The parser also handles an empty vector.
}

const std::vector<SyntaxError>& Parser::getErrors() const { return errors; }
bool Parser::hasErrors() const { return !errors.empty(); }

const Token& Parser::peek(std::size_t offset) const {
    static const Token eofToken = {"EOF", "", 1, 1};
    if (tokens.empty() || current + offset >= tokens.size()) return eofToken;
    return tokens[current + offset];
}

bool Parser::isAtEnd() const {
    return tokens.empty() || current >= tokens.size() ||
           peek().type == "EOF" || peek().lexeme == "EOF";
}

bool Parser::check(const std::string& lexeme) const {
    return !isAtEnd() && peek().lexeme == lexeme;
}

bool Parser::match(const std::string& lexeme) {
    if (check(lexeme)) { advance(); return true; }
    return false;
}

bool Parser::matchAny(const std::vector<std::string>& lexemes) {
    for (const auto& item : lexemes) if (match(item)) return true;
    return false;
}

Token Parser::advance() {
    if (!isAtEnd()) return tokens[current++];
    return peek();
}

Token Parser::consume(const std::string& lexeme, const std::string& message,
                      const std::string& code) {
    if (check(lexeme)) return advance();
    report(code, message, peek().line, peek().column);
    return Token{"", "", peek().line, peek().column};
}

void Parser::report(const std::string& code, const std::string& message,
                    int line, int column) {
    if (line < 0) line = peek().line;
    if (column < 0) column = peek().column;
    // Avoid flooding the report with repeated errors at the same token.
    if (!errors.empty() && errors.back().line == line &&
        errors.back().column == column && errors.back().code == code) return;
    errors.push_back({code, message, line, column});
}

void Parser::synchronize() {
    if (!isAtEnd()) advance();
    while (!isAtEnd()) {
        if (current > 0 && tokens[current - 1].lexeme == ".") return;
        if (peek().lexeme == "packet" || peek().lexeme == "update" ||
            peek().lexeme == "receive" || peek().lexeme == "broadcast" ||
            peek().lexeme == "route" || peek().lexeme == "transmit" ||
            peek().lexeme == "channel" || peek().lexeme == "respond" ||
            peek().lexeme == "}") return;
        advance();
    }
}

void Parser::synchronizeTo(const std::vector<std::string>& stops) {
    while (!isAtEnd()) {
        for (const auto& stop : stops) if (check(stop)) return;
        advance();
    }
}

bool Parser::isDataType(const std::string& word) const {
    return word == "byte" || word == "decimal" || word == "message" ||
           word == "glyph" || word == "signal";
}
bool Parser::isReturnType(const std::string& word) const {
    return isDataType(word) || word == "void";
}
bool Parser::isIdentifierToken(const Token& token) const {
    if (token.type == "IDENTIFIER" || token.type == "ID") return true;
    if (token.lexeme.empty() || !std::islower((unsigned char)token.lexeme[0])) return false;
    for (char c : token.lexeme)
        if (!(std::isalnum((unsigned char)c) || c == '_')) return false;
    static const std::vector<std::string> reserved = {
        "connect","disconnect","network","packet","update","to","route",
        "fallback","transmit","channel","send","respond","receive",
        "broadcast","byte","decimal","message","glyph","signal","void",
        "true","false"
    };
    return std::find(reserved.begin(), reserved.end(), token.lexeme) == reserved.end();
}
bool Parser::isLiteralToken(const Token& token) const {
    return token.type == "INTEGER_LITERAL" || token.type == "DECIMAL_LITERAL" ||
           token.type == "STRING_LITERAL" || token.type == "CHAR_LITERAL" ||
           token.type == "CHARACTER_LITERAL" || token.type == "BOOLEAN_LITERAL" ||
           token.lexeme == "true" || token.lexeme == "false";
}
std::shared_ptr<ASTNode> Parser::makeNode(const std::string& kind,
                                          const std::string& value, int line) const {
    if (line < 0) line = peek().line;
    return std::make_shared<ASTNode>(kind, value, line);
}

std::shared_ptr<ASTNode> Parser::parseProgram() {
    errors.clear();
    current = 0;
    auto root = makeNode("Program", "PING");

    if (!match("connect")) {
        report("SYN010", "Program must begin with 'connect'.");
        return root;
    }

    consume("{", "Expected '{' after 'connect'.", "SYN003");

    // Main-block order: globals, function definitions, executable statements.
    bool functionsStarted = false;
    bool statementsStarted = false;

    while (!isAtEnd() && !check("}")) {
        std::size_t before = current;

        if (check("packet")) {
            if (functionsStarted || statementsStarted) {
                report("SYN010",
                       "Global declarations must appear before functions and executable statements.");
            }
            auto node = parseDeclaration();
            if (node) root->children.push_back(node);
        }
        else if (check("channel")) {
            if (statementsStarted) {
                report("SYN010",
                       "Function definitions must appear before executable main-program statements.");
            }
            functionsStarted = true;
            auto node = parseFunction();
            if (node) root->children.push_back(node);
        }
        else {
            statementsStarted = true;
            auto node = parseStatement();
            if (node) root->children.push_back(node);
        }

        if (current == before) {
            report("SYN006", "Unexpected token in main program.");
            advance();
        }
    }

    if (!match("}")) {
        report("SYN002", "Missing closing '}' for the main program block.");
    }

    if (!match("disconnect")) {
        report("SYN010", "Expected 'disconnect' after the main program block.");
    }

    if (!isAtEnd()) {
        report("SYN010", "Unexpected content after 'disconnect'.");
    }
    return root;
}

std::shared_ptr<ASTNode> Parser::parseDeclaration() {
    Token start = consume("packet", "Expected 'packet' to begin a declaration.", "SYN007");
    if (!isDataType(peek().lexeme)) {
        report("SYN007", "Expected a valid datatype after 'packet'.");
        synchronize();
        return makeNode("InvalidDeclaration", "", start.line);
    }
    Token type = advance();

    if (!isIdentifierToken(peek())) {
        report("SYN007", "Expected a variable name after datatype.");
        synchronize();
        return makeNode("InvalidDeclaration", type.lexeme, start.line);
    }
    Token name = advance();

    auto node = makeNode("Declaration", name.lexeme, start.line);
    node->children.push_back(makeNode("DataType", type.lexeme, type.line));

    if (match("=")) {
        auto expression = parseExpression();
        if (expression) node->children.push_back(expression);
    }

    if (!match(".")) {
        report("SYN001", "Expected '.' after variable declaration.",
               peek().line, peek().column);
        synchronize();
    }
    return node;
}

std::shared_ptr<ASTNode> Parser::parseFunction() {
    Token start = advance(); // channel
    if (!isReturnType(peek().lexeme)) {
        report("SYN009", "Expected a return datatype after 'channel'.");
        synchronizeTo({"network", "}"});
        return makeNode("InvalidFunction", "", start.line);
    }
    Token returnType = advance();

    if (!isIdentifierToken(peek())) {
        report("SYN009", "Expected a function name.");
        synchronizeTo({"network", "}"});
        return makeNode("InvalidFunction", returnType.lexeme, start.line);
    }
    Token name = advance();
    auto function = makeNode("Function", name.lexeme, start.line);
    function->children.push_back(makeNode("ReturnType", returnType.lexeme, returnType.line));

    consume("(", "Expected '(' after function name.", "SYN005");
    auto params = makeNode("Parameters", "", name.line);
    if (!check(")")) {
        do {
            if (!isDataType(peek().lexeme)) {
                report("SYN009", "Expected a datatype in the parameter list.");
                synchronizeTo({")", "network"});
                break;
            }
            Token paramType = advance();
            if (!isIdentifierToken(peek())) {
                report("SYN009", "Expected a parameter name.");
                synchronizeTo({")", "network"});
                break;
            }
            Token paramName = advance();
            auto parameter = makeNode("Parameter", paramName.lexeme, paramName.line);
            parameter->children.push_back(makeNode("DataType", paramType.lexeme, paramType.line));
            params->children.push_back(parameter);
        } while (match(","));
    }
    consume(")", "Expected ')' after function parameters.", "SYN004");
    function->children.push_back(params);

    consume("network", "Expected 'network' before function body.", "SYN009");
    auto body = parseBlock("FunctionBody");
    function->children.push_back(body);

    // The semantic analyzer should enforce return type, exactly-one-final respond,
    // and prohibition of respond in void functions. The parser ensures respond is
    // syntactically a final function-body statement.
    if (returnType.lexeme != "void") {
        if (body->children.empty() || body->children.back()->kind != "Respond") {
            report("SYN009", "A non-void function must end with a 'respond' statement.",
                   body->line, 1);
        }
        for (std::size_t i = 0; i + 1 < body->children.size(); ++i) {
            if (body->children[i]->kind == "Respond")
                report("SYN009", "'respond' must be the final top-level statement of a function.",
                       body->children[i]->line, 1);
        }
    } else {
        for (const auto& child : body->children)
            if (child->kind == "Respond")
                report("SYN009", "A void function cannot contain 'respond'.", child->line, 1);
    }
    return function;
}

std::shared_ptr<ASTNode> Parser::parseBlock(const std::string& blockName) {
    Token opening = consume("{", "Expected '{' to begin block.", "SYN003");
    auto block = makeNode(blockName, "", opening.line);

    while (!isAtEnd() && !check("}")) {
        std::size_t before = current;
        auto statement = parseStatement();
        if (statement) block->children.push_back(statement);
        if (current == before) {
            report("SYN006", "Unexpected token inside block.");
            advance();
        }
    }

    if (!match("}")) report("SYN002", "Missing closing '}' for block.");
    return block;
}

std::shared_ptr<ASTNode> Parser::parseStatement() {
    if (check("packet")) return parseDeclaration();
    if (check("update")) return parseAssignment();
    if (check("receive")) return parseInput();
    if (check("broadcast")) return parseOutput();
    if (check("route")) return parseConditional();
    if (check("transmit")) return parseLoop();
    if (check("respond")) return parseRespond();
    if (check("send")) return parseCallStatement();
    if (check("channel")) {
        report("SYN010", "Nested function definitions are not allowed.");
        synchronize();
        return makeNode("InvalidNestedFunction");
    }
    report("SYN006", "Unexpected token; expected a valid PING statement.",
           peek().line, peek().column);
    synchronize();
    return makeNode("InvalidStatement");
}

std::shared_ptr<ASTNode> Parser::parseAssignment() {
    Token start = advance(); // update
    if (!isIdentifierToken(peek())) {
        report("SYN006", "Expected a variable name after 'update'.");
        synchronize();
        return makeNode("InvalidAssignment", "", start.line);
    }
    Token name = advance();
    consume("to", "Expected 'to' after variable name.", "SYN006");
    auto node = makeNode("Assignment", name.lexeme, start.line);
    auto expression = parseExpression();
    if (expression) node->children.push_back(expression);
    if (!match(".")) {
        report("SYN001", "Expected '.' after assignment.");
        synchronize();
    }
    return node;
}

std::shared_ptr<ASTNode> Parser::parseInput() {
    Token start = advance();
    auto node = makeNode("Input", "", start.line);
    consume("(", "Expected '(' after 'receive'.", "SYN005");
    if (!isIdentifierToken(peek())) {
        report("SYN006", "Expected a variable name inside receive().");
    } else {
        Token name = advance();
        node->value = name.lexeme;
    }
    consume(")", "Expected ')' after receive variable.", "SYN004");
    if (!match(".")) {
        report("SYN001", "Expected '.' after receive statement.");
        synchronize();
    }
    return node;
}

std::shared_ptr<ASTNode> Parser::parseOutput() {
    Token start = advance();
    auto node = makeNode("Output", "", start.line);
    consume("(", "Expected '(' after 'broadcast'.", "SYN005");
    auto expression = parseExpression();
    if (expression) node->children.push_back(expression);
    consume(")", "Expected ')' after broadcast expression.", "SYN004");
    if (!match(".")) {
        report("SYN001", "Expected '.' after broadcast statement.");
        synchronize();
    }
    return node;
}

std::shared_ptr<ASTNode> Parser::parseConditional() {
    Token start = advance();
    auto node = makeNode("Conditional", "", start.line);
    consume("(", "Expected '(' after 'route'.", "SYN005");
    auto condition = parseExpression();
    if (condition) node->children.push_back(condition);
    consume(")", "Expected ')' after route condition.", "SYN004");
    consume("network", "Expected 'network' after route condition.", "SYN006");
    node->children.push_back(parseBlock("ThenBlock"));

    if (match("fallback")) {
        consume("network", "Expected 'network' after 'fallback'.", "SYN006");
        node->children.push_back(parseBlock("ElseBlock"));
    }
    return node;
}

std::shared_ptr<ASTNode> Parser::parseLoop() {
    Token start = advance();
    auto node = makeNode("Loop", "", start.line);
    consume("(", "Expected '(' after 'transmit'.", "SYN005");
    auto condition = parseExpression();
    if (condition) node->children.push_back(condition);
    consume(")", "Expected ')' after transmit condition.", "SYN004");
    consume("network", "Expected 'network' after transmit condition.", "SYN006");
    node->children.push_back(parseBlock("LoopBody"));
    return node;
}

std::shared_ptr<ASTNode> Parser::parseRespond() {
    Token start = advance();
    auto node = makeNode("Respond", "", start.line);
    auto expression = parseExpression();
    if (expression) node->children.push_back(expression);
    if (!match(".")) {
        report("SYN001", "Expected '.' after respond statement.");
        synchronize();
    }
    return node;
}

std::shared_ptr<ASTNode> Parser::parseCallStatement() {
    Token start = peek();
    auto call = parseFunctionCall();
    if (!match(".")) {
        report("SYN001", "Expected '.' after standalone function call.");
        synchronize();
    }
    auto statement = makeNode("CallStatement", "", start.line);
    if (call) statement->children.push_back(call);
    return statement;
}

std::shared_ptr<ASTNode> Parser::parseFunctionCall() {
    Token start = consume("send", "Expected 'send' before function call.");
    if (!isIdentifierToken(peek())) {
        report("SYN008", "Expected function name after 'send'.");
        return makeNode("InvalidCall", "", start.line);
    }
    Token name = advance();
    auto call = makeNode("FunctionCall", name.lexeme, start.line);
    consume("(", "Expected '(' after function name.", "SYN005");
    if (!check(")")) {
        do {
            auto argument = parseExpression();
            if (argument) call->children.push_back(argument);
            if (isAtEnd()) break;
        } while (match(","));
    }
    consume(")", "Expected ')' after function arguments.", "SYN004");
    return call;
}

// --------------------------- Expression parser ---------------------------

bool Parser::isExpressionStart(const Token& token) const {
    return isLiteralToken(token) || isIdentifierToken(token) ||
           token.lexeme == "send" || token.lexeme == "(" ||
           token.lexeme == "!" || token.lexeme == "-";
}

std::shared_ptr<ASTNode> Parser::parseExpression() { return parseLogicalOr(); }

std::shared_ptr<ASTNode> Parser::parseLogicalOr() {
    auto left = parseLogicalAnd();
    while (match("||")) {
        Token op = tokens[current - 1];
        auto right = parseLogicalAnd();
        auto node = makeNode("BinaryExpression", op.lexeme, op.line);
        if (left) node->children.push_back(left);
        if (right) node->children.push_back(right);
        left = node;
    }
    return left;
}

std::shared_ptr<ASTNode> Parser::parseLogicalAnd() {
    auto left = parseEquality();
    while (match("&&")) {
        Token op = tokens[current - 1];
        auto right = parseEquality();
        auto node = makeNode("BinaryExpression", op.lexeme, op.line);
        if (left) node->children.push_back(left);
        if (right) node->children.push_back(right);
        left = node;
    }
    return left;
}

std::shared_ptr<ASTNode> Parser::parseEquality() {
    auto left = parseRelational();
    while (matchAny({"==", "!="})) {
        Token op = tokens[current - 1];
        auto right = parseRelational();
        auto node = makeNode("BinaryExpression", op.lexeme, op.line);
        if (left) node->children.push_back(left);
        if (right) node->children.push_back(right);
        left = node;
    }
    return left;
}

std::shared_ptr<ASTNode> Parser::parseRelational() {
    auto left = parseAdditive();
    if (matchAny({"<", ">", "<=", ">="})) {
        Token op = tokens[current - 1];
        auto right = parseAdditive();
        auto node = makeNode("BinaryExpression", op.lexeme, op.line);
        if (left) node->children.push_back(left);
        if (right) node->children.push_back(right);
        left = node;
        if (check("<") || check(">") || check("<=") || check(">=")) {
            report("SYN008", "Relational comparisons cannot be chained.");
            // Consume the remaining comparison and operand to allow recovery.
            advance();
            parseAdditive();
        }
    }
    return left;
}

std::shared_ptr<ASTNode> Parser::parseAdditive() {
    auto left = parseMultiplicative();
    while (matchAny({"+", "-"})) {
        Token op = tokens[current - 1];
        auto right = parseMultiplicative();
        auto node = makeNode("BinaryExpression", op.lexeme, op.line);
        if (left) node->children.push_back(left);
        if (right) node->children.push_back(right);
        left = node;
    }
    return left;
}

std::shared_ptr<ASTNode> Parser::parseMultiplicative() {
    auto left = parseUnary();
    while (matchAny({"*", "/", "%"})) {
        Token op = tokens[current - 1];
        auto right = parseUnary();
        auto node = makeNode("BinaryExpression", op.lexeme, op.line);
        if (left) node->children.push_back(left);
        if (right) node->children.push_back(right);
        left = node;
    }
    return left;
}

std::shared_ptr<ASTNode> Parser::parseUnary() {
    if (matchAny({"!", "-"})) {
        Token op = tokens[current - 1];
        auto node = makeNode("UnaryExpression", op.lexeme, op.line);
        auto operand = parseUnary();
        if (operand) node->children.push_back(operand);
        return node;
    }
    return parsePrimary();
}

std::shared_ptr<ASTNode> Parser::parsePrimary() {
    if (match("(")) {
        Token opening = tokens[current - 1];
        auto expression = parseExpression();
        consume(")", "Expected ')' after expression.", "SYN004");
        auto group = makeNode("GroupedExpression", "", opening.line);
        if (expression) group->children.push_back(expression);
        return group;
    }

    if (check("send")) return parseFunctionCall();

    if (isLiteralToken(peek())) {
        Token literal = advance();
        std::string kind = literal.type.empty() ? "Literal" : literal.type;
        return makeNode(kind, literal.lexeme, literal.line);
    }

    if (isIdentifierToken(peek())) {
        Token identifier = advance();
        return makeNode("Identifier", identifier.lexeme, identifier.line);
    }

    report("SYN008", "Expected a literal, identifier, function call or parenthesized expression.",
           peek().line, peek().column);
    if (!isAtEnd() && !check(".") && !check(")") && !check(",") &&
        !check("}") && !check("fallback")) advance();
    return makeNode("InvalidExpression");
}

// ------------------------------- AST output ------------------------------

void Parser::printAST(const std::shared_ptr<ASTNode>& root, std::ostream& out) const {
    if (!root) { out << "(empty AST)\n"; return; }

    // Iterative printing avoids depending on deep recursive output for malformed input.
    struct Item { std::shared_ptr<ASTNode> node; int depth; };
    std::vector<Item> stack;
    stack.push_back({root, 0});

    while (!stack.empty()) {
        Item item = stack.back();
        stack.pop_back();
        for (int i = 0; i < item.depth; ++i) out << "  ";
        out << item.node->kind;
        if (!item.node->value.empty()) out << ": " << item.node->value;
        out << " [line " << item.node->line << "]\n";

        for (auto it = item.node->children.rbegin();
             it != item.node->children.rend(); ++it) {
            if (*it) stack.push_back({*it, item.depth + 1});
        }
    }
}
