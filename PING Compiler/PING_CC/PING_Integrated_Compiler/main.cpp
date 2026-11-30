#include <iostream>
#include <fstream>
#include <string>
#include <vector>

#include "lexer.h"
#include "parser.h"
#include "semantic.h"

using namespace std;

int main(int argc, char* argv[]) {
    const string inputName = (argc > 1) ? argv[1] : "input.ping";
    ifstream inputFile(inputName.c_str());

    if (!inputFile.is_open()) {
        cerr << "Error: cannot open source file '" << inputName << "'.\n";
        return 1;
    }

    string line;
    while (getline(inputFile, line)) {
        source += line;
        source += '\n';
    }
    inputFile.close();

    ofstream out("output.txt");
    if (!out.is_open()) {
        cerr << "Error: cannot create output.txt.\n";
        return 1;
    }

    // PHASE 1: LEXICAL ANALYSIS
    out << "================ PING COMPILER ================\n";
    out << "\n[ PHASE 1: LEXICAL ANALYSIS ]\n";
    runLexer();
    writeOutput(out);

    if (errorCount > 0) {
        out << "\nCompilation stopped: lexical errors must be fixed first.\n";
        cout << "Lexical analysis failed. See output.txt.\n";
        return 1;
    }

    // Convert the lexer's fixed-size token array to the parser's vector interface.
    vector<Token> parserTokens;
    parserTokens.reserve(tokenCount);
    for (int i = 0; i < tokenCount; ++i) {
        parserTokens.push_back(Token(tokens[i].type, tokens[i].lexeme,
                                     tokens[i].line, tokens[i].column));
    }

    // PHASE 2: SYNTAX ANALYSIS
    out << "\n\n[ PHASE 2: SYNTAX ANALYSIS ]\n";
    Parser parser(parserTokens);
    shared_ptr<ASTNode> ast = parser.parseProgram();

    out << "\n===== ABSTRACT SYNTAX TREE =====\n";
    parser.printAST(ast, out);

    if (parser.hasErrors()) {
        out << "\n===== SYNTAX ERRORS =====\n";
        const vector<SyntaxError>& syntaxErrors = parser.getErrors();
        for (size_t i = 0; i < syntaxErrors.size(); ++i) {
            out << "[" << syntaxErrors[i].code << "] Line "
                << syntaxErrors[i].line << ", Column "
                << syntaxErrors[i].column << "\n"
                << syntaxErrors[i].message << "\n\n";
        }
        out << "SYNTAX ANALYSIS FAILED\n";
        out << "\nCompilation stopped: semantic analysis requires a valid syntax tree.\n";
        cout << "Syntax analysis failed. See output.txt.\n";
        return 1;
    }

    out << "SYNTAX ANALYSIS PASSED\n";

    // PHASE 3: SEMANTIC ANALYSIS
    out << "\n\n[ PHASE 3: SEMANTIC ANALYSIS ]\n";
    SemanticAnalyzer semantic;
    semantic.analyze(ast);
    semantic.printSymbolTable(out);
    semantic.printErrors(out);

    if (semantic.hasErrors()) {
        out << "\nSEMANTIC ANALYSIS FAILED\n";
        out << "COMPILATION FAILED\n";
        cout << "Semantic analysis failed. See output.txt.\n";
        return 1;
    }

    out << "\nSEMANTIC ANALYSIS PASSED\n";
    out << "\n========== COMPILATION SUCCESSFUL ==========\n";
    cout << "Compilation successful. All three phases passed.\n";
    cout << "Check output.txt for tokens, AST, symbol table and diagnostics.\n";
    return 0;
}
