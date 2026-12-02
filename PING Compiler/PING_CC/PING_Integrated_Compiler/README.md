## PING Integrated Compiler v1.0

### Project Overview

This pull request introduces **PING Integrated Compiler v1.0**, a compiler developed as part of the Compiler Construction course. The project focuses on designing and implementing a custom procedural programming language called **PING** and integrating the fundamental phases of compiler construction into a single working application.

PING uses its own set of keywords, data types, statements, operators, and syntax rules. The compiler processes PING source code through three major phases: Lexical Analysis, Syntax Analysis, and Semantic Analysis. Each phase performs a specific task and passes its results to the next phase, creating an integrated compilation pipeline.

The main objective is to demonstrate how a programming language is processed internally, from recognizing individual tokens to constructing an Abstract Syntax Tree (AST) and checking the semantic correctness of a program.

### 1. Custom Programming Language – PING

PING is a general-purpose procedural language designed with a distinctive networking-inspired syntax. It uses meaningful keywords to represent common programming operations.

Some of its main keywords include:

- `connect` and `disconnect` – Define the beginning and end of a program.
- `packet` – Declares variables.
- `channel` – Defines functions.
- `broadcast` – Displays output.
- `receive` – Handles input.
- `update` – Assigns or updates variable values.
- `route` – Represents conditional statements.
- `fallback` – Represents the alternative branch of a conditional.
- `transmit` – Represents looping.
- `send` – Calls a function.
- `respond` – Returns a value from a function.
- `network` – Introduces function and control-flow blocks.

The language supports the following data types:

- `byte`
- `decimal`
- `message`
- `glyph`
- `signal`
- `void` (for functions without a return value)

It also supports arithmetic, relational, equality, and logical operators.

### 2. Lexical Analysis

The first compiler phase is implemented in `lexer.cpp` and `lexer.h`.

The lexical analyzer reads the source code character by character and groups characters into meaningful tokens. Each token stores its type, lexeme, line number, and column number.

Its functionality includes:

- Recognition of PING language keywords and identifiers.
- Integer and decimal literal recognition.
- String and character literal recognition.
- Boolean literal recognition.
- Arithmetic operators such as `+`, `-`, `*`, `/`, and `%`.
- Relational and equality operators.
- Logical operators such as `&&`, `||`, and `!`.
- Recognition of punctuation and grouping symbols.
- Skipping whitespace and single-line comments.
- Validation of identifiers and numeric literals.
- Validation of string and character escape sequences.
- Detection and reporting of lexical errors with line and column information.

The lexer generates a token list that is passed to the parser for further processing.

### 3. Syntax Analysis

The second phase is implemented in `parser.cpp` and `parser.h`.

The parser uses a **Recursive Descent Parsing** approach to examine the token sequence and determine whether the source code follows the grammar and syntax rules of PING.

It supports parsing of:

- Variable declarations.
- Function definitions and parameter lists.
- Assignment and update statements.
- Input and output statements.
- Conditional statements with alternative branches.
- While-style loops.
- Function calls and return statements.
- Arithmetic and logical expressions.
- Relational and equality expressions.
- Unary operators and grouped expressions.

The parser also constructs an **Abstract Syntax Tree (AST)** representing the structure of the source program.

Syntax errors are reported with diagnostic codes and corresponding line and column information. The parser also includes synchronization mechanisms to recover from certain syntax errors and continue parsing where possible.

### 4. Semantic Analysis

The third phase is implemented in `semantic.cpp` and `semantic.h`.

The semantic analyzer traverses the Abstract Syntax Tree and checks whether the program follows the language's semantic rules.

Its responsibilities include:

- Variable declaration and duplicate declaration checking.
- Detection of undeclared variables.
- Data type compatibility checking.
- Assignment and initialization validation.
- Function declaration and duplicate function checking.
- Function parameter and argument validation.
- Function return type checking.
- Scope management and variable visibility.
- Detection of invalid operations between incompatible data types.
- Validation of conditional and loop expressions.
- Constant expression evaluation for applicable numeric checks.
- Validation of byte values within the supported range of 0–255.

The analyzer maintains a symbol table containing information such as variable names, data types, scope identifiers, declaration lines, and initialization status.

It also maintains function information and scope information to support semantic validation.

### 5. Error Handling and Diagnostics

The compiler includes error detection and reporting mechanisms across its three phases.

- Lexical errors identify invalid characters, malformed literals, and invalid identifiers.
- Syntax errors identify violations of the language grammar and expected statement structures.
- Semantic errors identify issues such as undeclared variables, duplicate declarations, incompatible assignments, and invalid function usage.

Each phase reports its errors separately. Compilation stops when lexical or syntax errors prevent the next phase from running. Semantic errors are reported after successful lexical and syntax analysis.

### 6. Integrated Compilation Pipeline

The project integrates all three compiler phases through `main.cpp`.

The compilation process follows this sequence:

1. The source file is read by the main application.
2. The lexer scans the source code and generates tokens.
3. The generated tokens are converted into the vector interface required by the parser.
4. The parser processes the tokens and constructs the Abstract Syntax Tree.
5. The semantic analyzer examines the AST and performs semantic checks.
6. The compiler generates a consolidated report containing the relevant output from each phase.

The compiler stops if lexical or syntax errors are detected. If all three phases complete without errors, the program reports successful compilation.

### 7. Output and Reporting

The compiler generates an `output.txt` report containing:

- Lexical analysis results and token lists.
- Abstract Syntax Tree representation.
- Syntax error information, when applicable.
- Semantic symbol table.
- Semantic error information, when applicable.
- Compilation status.

This report makes it easier to examine how the compiler processes a source program and identify errors during compilation.

### 8. Sample Programs and Testing

The project includes sample PING source files for testing the compiler.

`input.ping` demonstrates several language constructs, including variable declarations, different data types, function definitions, function calls, input/output statements, arithmetic expressions, nested conditional statements, and loops.

`integration_test.ping` provides a smaller integration test involving variable declaration, function definition, function invocation, assignment, and output.

The accompanying integration test output demonstrates successful execution of all three compiler phases, including token generation, AST construction, symbol table generation, and semantic validation.

### 9. Project Structure

The project contains the following main files:

- `main.cpp` – Coordinates the compilation process and integrates all three phases.
- `lexer.cpp` / `lexer.h` – Implements lexical analysis.
- `parser.cpp` / `parser.h` – Implements recursive descent parsing and AST construction.
- `semantic.cpp` / `semantic.h` – Implements semantic analysis and symbol table management.
- `token.h` – Provides the shared token structure used across compiler components.
- `input.ping` – Main sample source program.
- `integration_test.ping` – Sample integration test.
- `integration_test_output.txt` – Demonstration of successful integration testing.
- `README.txt` – Contains project setup and execution instructions.

### 10. Technologies and Requirements

- Programming Language: C++
- Standard: C++11
- Compiler: GCC / MinGW (g++)
- Core Concepts: Lexical Analysis, Recursive Descent Parsing, Abstract Syntax Trees, Semantic Analysis, Symbol Tables, Scope Management, and Error Handling.

### Project Objective

The project demonstrates the implementation and integration of the fundamental stages of compiler construction through a custom-designed programming language. It provides practical experience in language design, tokenization, parsing, syntax tree construction, semantic validation, and the coordination of multiple compiler components into a single application.

This submission includes the integrated compiler source code, sample PING programs, integration test output, and project documentation.
