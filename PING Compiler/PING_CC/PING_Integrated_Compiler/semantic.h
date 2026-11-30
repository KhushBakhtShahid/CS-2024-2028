#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "parser.h"
#include <string>
#include <vector>
#include <memory>
#include <iostream>

using namespace std;

// Stores information about each variable
struct SymbolInfo {
    string name;
    string type;
    int scopeId;
    int line;
    bool initialized;
};

// Stores information about semantic errors
struct SemanticError {
    string code;
    string message;
    int line;
};

// Stores information about each function
struct FunctionInfo {
    string name;
    string returnType;
    vector<string> parameterTypes;
    vector<string> parameterNames;
    int line;
};

// Stores information about each scope
struct ScopeInfo {
    int id;
    int parentId;
};

class SemanticAnalyzer {
private:
    vector<SymbolInfo> symbolTable;
    vector<SemanticError> errors;
    vector<FunctionInfo> functions;
    vector<ScopeInfo> scopes;

    int currentScope;
    int nextScopeId;

    string currentFunctionReturnType;
    bool insideFunction;

    // Scope management
    void enterScope();
    void exitScope();

    // Variable management
    void addVariable(const string& name, const string& type,
                     int line, bool initialized);

    SymbolInfo* findVariable(const string& name);
    SymbolInfo* findVariableInCurrentScope(const string& name);

    // Function management
    FunctionInfo* findFunction(const string& name);
    void addFunction(const shared_ptr<ASTNode>& node);

    // Error handling
    void addError(const string& code, const string& message, int line);

    // Program and statement analysis
    void analyzeProgram(const shared_ptr<ASTNode>& node);
    void analyzeNode(const shared_ptr<ASTNode>& node);
    void analyzeDeclaration(const shared_ptr<ASTNode>& node);
    void analyzeFunction(const shared_ptr<ASTNode>& node);
    void analyzeAssignment(const shared_ptr<ASTNode>& node);
    void analyzeInput(const shared_ptr<ASTNode>& node);
    void analyzeConditional(const shared_ptr<ASTNode>& node);
    void analyzeLoop(const shared_ptr<ASTNode>& node);
    void analyzeRespond(const shared_ptr<ASTNode>& node);
    void analyzeFunctionCall(const shared_ptr<ASTNode>& node);

    // Expression analysis
    string analyzeExpression(const shared_ptr<ASTNode>& node);
    string analyzeBinaryExpression(const shared_ptr<ASTNode>& node);
    string analyzeUnaryExpression(const shared_ptr<ASTNode>& node);

    // Type checking
    bool isNumericType(const string& type);
    bool isAssignable(const string& targetType, const string& sourceType);
    bool isValidCondition(const string& type);

    // Constant expression checking
    bool evaluateConstant(const shared_ptr<ASTNode>& node,
                         double& result);

public:
    SemanticAnalyzer();

    void analyze(const shared_ptr<ASTNode>& root);

    const vector<SemanticError>& getErrors() const;
    const vector<SymbolInfo>& getSymbolTable() const;

    bool hasErrors() const;
    int getErrorCount() const;

    void printSymbolTable(ostream& out = cout) const;
    void printErrors(ostream& out = cout) const;
};

#endif
