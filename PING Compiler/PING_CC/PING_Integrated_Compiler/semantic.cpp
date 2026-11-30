#include "semantic.h"
#include <sstream>
#include <cstdlib>
#include <cmath>

// Constructor
SemanticAnalyzer::SemanticAnalyzer() {
    currentScope = 0;
    nextScopeId = 1;

    insideFunction = false;
    currentFunctionReturnType = "";

    ScopeInfo globalScope;
    globalScope.id = 0;
    globalScope.parentId = -1;

    scopes.push_back(globalScope);
}

// Add semantic error
void SemanticAnalyzer::addError(const string& code,
                                const string& message,
                                int line) {
    SemanticError error;

    error.code = code;
    error.message = message;
    error.line = line;

    errors.push_back(error);
}

// Scope management
void SemanticAnalyzer::enterScope() {
    ScopeInfo scope;

    scope.id = nextScopeId++;
    scope.parentId = currentScope;

    scopes.push_back(scope);
    currentScope = scope.id;
}

void SemanticAnalyzer::exitScope() {
    for (size_t i = 0; i < scopes.size(); i++) {
        if (scopes[i].id == currentScope) {
            currentScope = scopes[i].parentId;
            return;
        }
    }
}

// Find variable in current scope only
SymbolInfo* SemanticAnalyzer::findVariableInCurrentScope(
    const string& name) {

    for (size_t i = 0; i < symbolTable.size(); i++) {
        if (symbolTable[i].name == name &&
            symbolTable[i].scopeId == currentScope) {
            return &symbolTable[i];
        }
    }

    return NULL;
}

// Find variable in current and parent scopes
SymbolInfo* SemanticAnalyzer::findVariable(const string& name) {
    int scope = currentScope;

    while (scope != -1) {

        for (size_t i = 0; i < symbolTable.size(); i++) {
            if (symbolTable[i].name == name &&
                symbolTable[i].scopeId == scope) {
                return &symbolTable[i];
            }
        }

        int parent = -1;

        for (size_t i = 0; i < scopes.size(); i++) {
            if (scopes[i].id == scope) {
                parent = scopes[i].parentId;
                break;
            }
        }

        scope = parent;
    }

    return NULL;
}

// Add variable to symbol table
void SemanticAnalyzer::addVariable(const string& name,
                                   const string& type,
                                   int line,
                                   bool initialized) {

    if (findVariableInCurrentScope(name) != NULL) {
        addError("PSEM-001",
                 "Variable '" + name +
                 "' is already declared in this scope.",
                 line);
        return;
    }

    SymbolInfo symbol;

    symbol.name = name;
    symbol.type = type;
    symbol.scopeId = currentScope;
    symbol.line = line;
    symbol.initialized = initialized;

    symbolTable.push_back(symbol);
}

// Find function
FunctionInfo* SemanticAnalyzer::findFunction(const string& name) {

    for (size_t i = 0; i < functions.size(); i++) {
        if (functions[i].name == name) {
            return &functions[i];
        }
    }

    return NULL;
}

// Add function information
void SemanticAnalyzer::addFunction(const shared_ptr<ASTNode>& node) {

    if (!node || node->children.size() < 2)
        return;

    if (findFunction(node->value) != NULL) {
        addError("PSEM-009",
                 "Function '" + node->value +
                 "' is already declared.",
                 node->line);
        return;
    }

    FunctionInfo function;

    function.name = node->value;
    function.returnType = node->children[0]->value;
    function.line = node->line;

    shared_ptr<ASTNode> parameters = node->children[1];

    if (parameters) {
        for (size_t i = 0; i < parameters->children.size(); i++) {

            shared_ptr<ASTNode> parameter =
                parameters->children[i];

            if (!parameter || parameter->children.empty())
                continue;

            function.parameterNames.push_back(parameter->value);

            function.parameterTypes.push_back(
                parameter->children[0]->value
            );
        }
    }

    if (function.parameterTypes.size() > 10) {
        addError("PSEM-016",
                 "A function cannot have more than 10 parameters.",
                 node->line);
    }

    functions.push_back(function);
}

// Type checking helpers
bool SemanticAnalyzer::isNumericType(const string& type) {
    return type == "byte" || type == "decimal";
}

bool SemanticAnalyzer::isAssignable(const string& targetType,
                                    const string& sourceType) {

    if (targetType == sourceType)
        return true;

    // byte can be converted to decimal
    if (targetType == "decimal" && sourceType == "byte")
        return true;

    return false;
}

bool SemanticAnalyzer::isValidCondition(const string& type) {
    return type == "signal";
}

// Main analysis function
void SemanticAnalyzer::analyze(const shared_ptr<ASTNode>& root) {

    symbolTable.clear();
    errors.clear();
    functions.clear();
    scopes.clear();

    currentScope = 0;
    nextScopeId = 1;

    insideFunction = false;
    currentFunctionReturnType = "";

    ScopeInfo globalScope;
    globalScope.id = 0;
    globalScope.parentId = -1;

    scopes.push_back(globalScope);

    if (!root) {
        addError("PSEM-005", "Empty syntax tree.", 1);
        return;
    }

    analyzeProgram(root);
}

// Analyze complete program
void SemanticAnalyzer::analyzeProgram(
    const shared_ptr<ASTNode>& node) {

    if (!node)
        return;

    for (size_t i = 0; i < node->children.size(); i++) {
        analyzeNode(node->children[i]);
    }
}

// Analyze nodes according to their kind
void SemanticAnalyzer::analyzeNode(
    const shared_ptr<ASTNode>& node) {

    if (!node)
        return;

    string kind = node->kind;

    if (kind == "Program") {
        analyzeProgram(node);
    }

    else if (kind == "Declaration") {
        analyzeDeclaration(node);
    }

    else if (kind == "Function") {
        analyzeFunction(node);
    }

    else if (kind == "Assignment") {
        analyzeAssignment(node);
    }

    else if (kind == "Input") {
        analyzeInput(node);
    }

    else if (kind == "Output") {
        if (!node->children.empty())
            analyzeExpression(node->children[0]);
    }

    else if (kind == "Conditional") {
        analyzeConditional(node);
    }

    else if (kind == "Loop") {
        analyzeLoop(node);
    }

    else if (kind == "Respond") {
        analyzeRespond(node);
    }

    else if (kind == "CallStatement") {
        if (!node->children.empty())
            analyzeFunctionCall(node->children[0]);
    }

    else if (kind == "FunctionCall") {
        analyzeFunctionCall(node);
    }

    else if (kind == "ThenBlock" ||
             kind == "ElseBlock" ||
             kind == "LoopBody" ||
             kind == "Block") {

        enterScope();

        for (size_t i = 0; i < node->children.size(); i++) {
            analyzeNode(node->children[i]);
        }

        exitScope();
    }

    else {
        // Analyze children of any other container node
        for (size_t i = 0; i < node->children.size(); i++) {
            analyzeNode(node->children[i]);
        }
    }
}

// Analyze variable declaration
void SemanticAnalyzer::analyzeDeclaration(
    const shared_ptr<ASTNode>& node) {

    if (!node || node->children.empty())
        return;

    string variableName = node->value;
    string variableType = node->children[0]->value;

    bool initialized = false;

    if (node->children.size() > 1) {

        string expressionType =
            analyzeExpression(node->children[1]);

        initialized = true;

        if (!isAssignable(variableType, expressionType)) {
            addError("PSEM-004",
                     "Cannot initialize '" + variableName +
                     "' of type " + variableType +
                     " with type " + expressionType + ".",
                     node->line);
        }

        if (variableType == "byte") {
            double value;

            if (evaluateConstant(node->children[1], value)) {
                if (value < 0 || value > 255 ||
                    floor(value) != value) {

                    addError("PSEM-007",
                             "Value assigned to byte variable '" +
                             variableName +
                             "' must be an integer between 0 and 255.",
                             node->line);
                }
            }
        }
    }

    addVariable(variableName, variableType,
                node->line, initialized);
}

// Analyze function definition
void SemanticAnalyzer::analyzeFunction(
    const shared_ptr<ASTNode>& node) {

    if (!node || node->children.size() < 3)
        return;

    size_t oldErrorCount = errors.size();

    addFunction(node);

    // Duplicate function should not be analyzed again
    if (errors.size() > oldErrorCount)
        return;

    string previousReturnType = currentFunctionReturnType;
    bool previousInsideFunction = insideFunction;

    currentFunctionReturnType = node->children[0]->value;
    insideFunction = true;

    enterScope();

    shared_ptr<ASTNode> parameters = node->children[1];

    if (parameters) {

        for (size_t i = 0; i < parameters->children.size(); i++) {

            shared_ptr<ASTNode> parameter =
                parameters->children[i];

            if (!parameter || parameter->children.empty())
                continue;

            string name = parameter->value;
            string type = parameter->children[0]->value;

            if (findVariableInCurrentScope(name) != NULL) {
                addError("PSEM-016",
                         "Duplicate parameter '" + name + "'.",
                         parameter->line);
            }
            else {
                addVariable(name, type, parameter->line, true);
            }
        }
    }

    shared_ptr<ASTNode> body = node->children[2];

    if (body) {
        for (size_t i = 0; i < body->children.size(); i++) {
            analyzeNode(body->children[i]);
        }
    }

    exitScope();

    currentFunctionReturnType = previousReturnType;
    insideFunction = previousInsideFunction;
}

// Analyze assignment
void SemanticAnalyzer::analyzeAssignment(
    const shared_ptr<ASTNode>& node) {

    if (!node || node->children.empty())
        return;

    SymbolInfo* variable = findVariable(node->value);

    if (variable == NULL) {
        addError("PSEM-002",
                 "Variable '" + node->value +
                 "' is not declared.",
                 node->line);

        analyzeExpression(node->children[0]);
        return;
    }

    string expressionType =
        analyzeExpression(node->children[0]);

    if (!isAssignable(variable->type, expressionType)) {
        addError("PSEM-004",
                 "Cannot assign type " + expressionType +
                 " to variable '" + node->value +
                 "' of type " + variable->type + ".",
                 node->line);
    }
    else {
        variable->initialized = true;
    }

    if (variable->type == "byte") {

        double value;

        if (evaluateConstant(node->children[0], value)) {

            if (value < 0 || value > 255 ||
                floor(value) != value) {

                addError("PSEM-007",
                         "Assigned value must be an integer between 0 and 255.",
                         node->line);
            }
        }
    }
}

// Analyze input statement
void SemanticAnalyzer::analyzeInput(
    const shared_ptr<ASTNode>& node) {

    if (!node)
        return;

    SymbolInfo* variable = findVariable(node->value);

    if (variable == NULL) {
        addError("PSEM-002",
                 "Variable '" + node->value +
                 "' is not declared.",
                 node->line);
    }
    else {
        variable->initialized = true;
    }
}

// Analyze conditional statement
void SemanticAnalyzer::analyzeConditional(
    const shared_ptr<ASTNode>& node) {

    if (!node || node->children.size() < 2)
        return;

    string conditionType =
        analyzeExpression(node->children[0]);

    if (!isValidCondition(conditionType)) {
        addError("PSEM-006",
                 "Condition must have signal type.",
                 node->children[0]->line);
    }

    analyzeNode(node->children[1]);

    if (node->children.size() > 2) {
        analyzeNode(node->children[2]);
    }
}

// Analyze loop statement
void SemanticAnalyzer::analyzeLoop(
    const shared_ptr<ASTNode>& node) {

    if (!node || node->children.size() < 2)
        return;

    string conditionType =
        analyzeExpression(node->children[0]);

    if (!isValidCondition(conditionType)) {
        addError("PSEM-006",
                 "Loop condition must have signal type.",
                 node->children[0]->line);
    }

    analyzeNode(node->children[1]);
}

// Analyze respond statement
void SemanticAnalyzer::analyzeRespond(
    const shared_ptr<ASTNode>& node) {

    if (!node || node->children.empty())
        return;

    if (!insideFunction) {
        addError("PSEM-013",
                 "Respond statement cannot be used outside a function.",
                 node->line);

        analyzeExpression(node->children[0]);
        return;
    }

    if (currentFunctionReturnType == "void") {
        addError("PSEM-015",
                 "Void function cannot return a value.",
                 node->line);

        analyzeExpression(node->children[0]);
        return;
    }

    string expressionType =
        analyzeExpression(node->children[0]);

    if (!isAssignable(currentFunctionReturnType, expressionType)) {
        addError("PSEM-014",
                 "Returned type " + expressionType +
                 " does not match function return type " +
                 currentFunctionReturnType + ".",
                 node->line);
    }
}

// Analyze function call
void SemanticAnalyzer::analyzeFunctionCall(
    const shared_ptr<ASTNode>& node) {

    if (!node)
        return;

    FunctionInfo* function = findFunction(node->value);

    if (function == NULL) {
        addError("PSEM-010",
                 "Function '" + node->value +
                 "' is not declared before this call.",
                 node->line);

        for (size_t i = 0; i < node->children.size(); i++) {
            analyzeExpression(node->children[i]);
        }

        return;
    }

    if (node->children.size() != function->parameterTypes.size()) {
        addError("PSEM-011",
                 "Incorrect number of arguments in call to function '" +
                 node->value + "'.",
                 node->line);
    }

    size_t count = node->children.size();

    if (count > function->parameterTypes.size())
        count = function->parameterTypes.size();

    for (size_t i = 0; i < node->children.size(); i++) {

        string argumentType =
            analyzeExpression(node->children[i]);

        if (i < count) {

            string parameterType =
                function->parameterTypes[i];

            if (!isAssignable(parameterType, argumentType)) {
                addError("PSEM-012",
                         "Argument " + to_string(i + 1) +
                         " has an incompatible type in call to '" +
                         node->value + "'.",
                         node->children[i]->line);
            }
        }
    }
}
// Analyze any expression
string SemanticAnalyzer::analyzeExpression(
    const shared_ptr<ASTNode>& node) {

    if (!node)
        return "unknown";

    string kind = node->kind;

    // Integer literal
    if (kind == "INTEGER_LITERAL")
        return "byte";

    // Decimal literal
    if (kind == "DECIMAL_LITERAL")
        return "decimal";

    // String literal
    if (kind == "STRING_LITERAL")
        return "message";

    // Character literal
    if (kind == "CHAR_LITERAL")
        return "glyph";

    // Boolean literal
    if (kind == "BOOLEAN_LITERAL")
        return "signal";

    // Identifier
    if (kind == "Identifier") {

        SymbolInfo* variable = findVariable(node->value);

        if (variable == NULL) {
            addError("PSEM-002",
                     "Variable '" + node->value +
                     "' is not declared.",
                     node->line);

            return "unknown";
        }

        if (!variable->initialized) {
            addError("PSEM-003",
                     "Variable '" + node->value +
                     "' is used before initialization.",
                     node->line);
        }

        return variable->type;
    }

    // Binary expression
    if (kind == "BinaryExpression")
        return analyzeBinaryExpression(node);

    // Unary expression
    if (kind == "UnaryExpression")
        return analyzeUnaryExpression(node);

    // Grouped expression
    if (kind == "GroupedExpression") {
        if (!node->children.empty())
            return analyzeExpression(node->children[0]);
    }

    // Function call used as an expression
    if (kind == "FunctionCall") {

        FunctionInfo* function = findFunction(node->value);

        analyzeFunctionCall(node);

        if (function != NULL)
            return function->returnType;

        return "unknown";
    }

    return "unknown";
}

// Analyze binary operators
string SemanticAnalyzer::analyzeBinaryExpression(
    const shared_ptr<ASTNode>& node) {

    if (!node || node->children.size() < 2)
        return "unknown";

    string leftType =
        analyzeExpression(node->children[0]);

    string rightType =
        analyzeExpression(node->children[1]);

    string op = node->value;

    if (leftType == "unknown" || rightType == "unknown")
        return "unknown";

    // Logical operators
    if (op == "&&" || op == "||") {

        if (leftType == "signal" && rightType == "signal")
            return "signal";

        addError("PSEM-005",
                 "Logical operators require signal operands.",
                 node->line);

        return "unknown";
    }

    // Equality operators
    if (op == "==" || op == "!=") {

        if (leftType == rightType ||
            (isNumericType(leftType) &&
             isNumericType(rightType))) {

            return "signal";
        }

        addError("PSEM-005",
                 "Incompatible types used with equality operator.",
                 node->line);

        return "unknown";
    }

    // Relational operators
    if (op == "<" || op == ">" ||
        op == "<=" || op == ">=") {

        if (isNumericType(leftType) &&
            isNumericType(rightType)) {

            return "signal";
        }

        addError("PSEM-005",
                 "Relational operators require numeric operands.",
                 node->line);

        return "unknown";
    }

    // Arithmetic operators
    if (op == "+" || op == "-" ||
        op == "*" || op == "/" ||
        op == "%") {

        if (!isNumericType(leftType) ||
            !isNumericType(rightType)) {

            addError("PSEM-005",
                     "Arithmetic operators require numeric operands.",
                     node->line);

            return "unknown";
        }

        // Modulo requires integer operands
        if (op == "%" &&
            (leftType != "byte" || rightType != "byte")) {

            addError("PSEM-005",
                     "Modulo operator requires byte operands.",
                     node->line);

            return "unknown";
        }

        // Check division and modulo by zero
        if (op == "/" || op == "%") {

            double value;

            if (evaluateConstant(node->children[1], value) &&
                value == 0) {

                addError("PSEM-008",
                         "Division or modulo by zero is not allowed.",
                         node->line);
            }
        }

        if (leftType == "decimal" ||
            rightType == "decimal") {

            return "decimal";
        }

        return "byte";
    }

    return "unknown";
}

// Analyze unary operators
string SemanticAnalyzer::analyzeUnaryExpression(
    const shared_ptr<ASTNode>& node) {

    if (!node || node->children.empty())
        return "unknown";

    string operandType =
        analyzeExpression(node->children[0]);

    if (operandType == "unknown")
        return "unknown";

    string op = node->value;

    // Logical NOT
    if (op == "!") {

        if (operandType == "signal")
            return "signal";

        addError("PSEM-005",
                 "Logical NOT requires a signal operand.",
                 node->line);

        return "unknown";
    }

    // Unary minus
    if (op == "-") {

        if (isNumericType(operandType))
            return operandType;

        addError("PSEM-005",
                 "Unary minus requires a numeric operand.",
                 node->line);

        return "unknown";
    }

    return "unknown";
}

// Evaluate constant expressions
bool SemanticAnalyzer::evaluateConstant(
    const shared_ptr<ASTNode>& node,
    double& result) {

    if (!node)
        return false;

    string kind = node->kind;

    if (kind == "INTEGER_LITERAL" ||
        kind == "DECIMAL_LITERAL") {

        stringstream ss(node->value);

        ss >> result;

        return !ss.fail() && ss.eof();
    }

    if (kind == "GroupedExpression") {

        if (!node->children.empty())
            return evaluateConstant(node->children[0], result);
    }

    if (kind == "UnaryExpression") {

        if (node->children.empty())
            return false;

        double value;

        if (!evaluateConstant(node->children[0], value))
            return false;

        if (node->value == "-")
            result = -value;

        else
            return false;

        return true;
    }

    if (kind == "BinaryExpression") {

        if (node->children.size() < 2)
            return false;

        double left, right;

        if (!evaluateConstant(node->children[0], left))
            return false;

        if (!evaluateConstant(node->children[1], right))
            return false;

        string op = node->value;

        if (op == "+")
            result = left + right;

        else if (op == "-")
            result = left - right;

        else if (op == "*")
            result = left * right;

        else if (op == "/") {
            if (right == 0)
                return false;

            result = left / right;
        }

        else if (op == "%") {
            if (right == 0 ||
                floor(left) != left ||
                floor(right) != right)
                return false;

            result = fmod(left, right);
        }

        else
            return false;

        return true;
    }

    return false;
}

// Return semantic errors
const vector<SemanticError>& SemanticAnalyzer::getErrors() const {
    return errors;
}

// Return symbol table
const vector<SymbolInfo>& SemanticAnalyzer::getSymbolTable() const {
    return symbolTable;
}

// Check whether errors exist
bool SemanticAnalyzer::hasErrors() const {
    return !errors.empty();
}

// Return total error count
int SemanticAnalyzer::getErrorCount() const {
    return (int)errors.size();
}

// Print symbol table
void SemanticAnalyzer::printSymbolTable(ostream& out) const {

    out << "\n========== SYMBOL TABLE ==========\n";

    out << "Name\tType\tScope\tLine\tInitialized\n";

    for (size_t i = 0; i < symbolTable.size(); i++) {

        out << symbolTable[i].name << "\t"
            << symbolTable[i].type << "\t"
            << symbolTable[i].scopeId << "\t"
            << symbolTable[i].line << "\t"
            << (symbolTable[i].initialized ? "Yes" : "No")
            << "\n";
    }

    out << "==================================\n";
}

// Print semantic errors
void SemanticAnalyzer::printErrors(ostream& out) const {

    out << "\n========== SEMANTIC ERRORS ==========\n";

    if (errors.empty()) {
        out << "No semantic errors found.\n";
    }

    else {

        for (size_t i = 0; i < errors.size(); i++) {

            out << errors[i].code << " | "
                << "Line " << errors[i].line << " | "
                << errors[i].message << "\n";
        }
    }

    out << "Total Errors: " << errors.size() << "\n";
    out << "=====================================\n";
}
