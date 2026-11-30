PING Integrated Compiler
=======================

This project integrates the supplied Lexer, Parser, and Semantic Analyzer.

Files
-----
main.cpp       Runs all compiler phases in order.
lexer.cpp/.h   Lexical analyzer supplied in the lexer archive.
parser.cpp/.h  Recursive-descent parser and AST supplied in the parser archive.
semantic.cpp/.h Semantic analyzer supplied in the semantic archive.
token.h        One shared Token definition (the parser's interface version).
input.ping     Sample source program.
output.txt     Generated compiler report.

Build (g++ / MinGW)
-------------------
g++ -std=c++11 -Wall -Wextra main.cpp lexer.cpp parser.cpp semantic.cpp -o ping_compiler

Run
---
Windows:
    .\ping_compiler.exe
    .\ping_compiler.exe another_file.ping

Linux/macOS:
    ./ping_compiler
    ./ping_compiler another_file.ping

The report is written to output.txt in the current working directory.

Pipeline
--------
1. Lexer scans source and produces tokens. Lexical errors stop compilation.
2. Parser consumes the token vector and constructs an AST. Syntax errors stop
   compilation before semantic analysis.
3. Semantic analyzer traverses the AST and reports symbol-table/type errors.

Integration note
----------------
The lexer stores tokens in a fixed-size Token array; the parser accepts
std::vector<Token>. main.cpp converts between these interfaces. All phases
include the single shared token.h. The parser's ASTNode structure is shared
with the semantic analyzer through parser.h.

examples/      Five example programs (1 accepted, 4 rejected) from the manual.
