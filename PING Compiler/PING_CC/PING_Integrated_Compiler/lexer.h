
#ifndef LEXER_H
#define LEXER_H

#include "token.h"
#include <string>
#include <fstream>

using namespace std;

const int MAX_TOKENS = 10000;
const int MAX_ERRORS = 1000;

struct LexicalError {
    string message;
    int line;
    int column;
};

extern Token tokens[MAX_TOKENS];
extern LexicalError errors[MAX_ERRORS];

extern int tokenCount;
extern int errorCount;

extern string source;

void runLexer();
void writeOutput(ofstream& out);

#endif
