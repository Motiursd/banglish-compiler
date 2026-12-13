# Banglish Compiler

A complete 4-stage compiler and interpreter for **Banglish** written in **C++17**, featuring a hand-written Lexer, Recursive Descent Parser with AST, Semantic Analyzer with Symbol Table and scoping, AST Interpreter with runtime error handling, test suites, and a web playground UI.

## Features & Language Specification

- **Keywords:** `dhoro` (declare), `likho` (print), `poro` (input), `jodi` (if), `nahole` (else), `jotokkhon` (while), `kaj` (function), `ferot` (return)
- **Data Types:** `int`, `float`, `string`
- **Operators:**
  - Arithmetic: `+`, `-`, `*`, `/`, `%`
  - Comparison: `==`, `!=`, `<`, `<=`, `>`, `>=`
  - Logical: `&&`, `||`, `!`
- **Comments:** Single-line `//`
- **Diagnostics:** Line and column reporting for Lexical, Syntax, Semantic, and Runtime errors without crashing.

## Project Structure

```text
banglish-compiler/
├── src/
│   ├── lexer/
│   │   ├── token.h
│   │   └── lexer.h
│   ├── parser/
│   │   ├── ast.h
│   │   └── parser.h
│   ├── semantic/
│   │   └── semantic.h
│   ├── interpreter/
│   │   └── interpreter.h
│   └── main.cpp
├── tests/
│   ├── valid/
│   │   ├── factorial.bng
│   │   ├── fibonacci.bng
│   │   ├── prime.bng
│   │   ├── sum_n.bng
│   │   └── func_call.bng
│   └── invalid/
│       ├── lex_error.bng
│       ├── syntax_error.bng
│       ├── semantic_undeclared.bng
│       ├── semantic_args.bng
│       └── runtime_div_zero.bng
├── ui/
│   ├── index.html
│   └── server.py
└── docs/
    └── project_report.md