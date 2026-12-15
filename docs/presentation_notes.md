# Presentation & Live Demo Notes

## 1. Project Pitch (1 Minute)
- Built **Banglish Compiler**, a 4-stage compiler and AST interpreter in **C++17** supporting Banglish keywords (`dhoro`, `likho`, `poro`, `jodi`, `nahole`, `jotokkhon`, `kaj`, `ferot`), expressions, scoping, error reporting with line/column numbers, test suites, and a web playground UI.

## 2. Live Demo Sequence
1. Open `ui/index.html` in browser to show the Banglish Playground interface, sample selector, file loader, and `poro()` input box.
2. Run a valid program (`tests\valid\func_call.bng`) from terminal to show clean execution output.
3. Run with `--tokens` flag to inspect lexical tokens and positions.
4. Run invalid programs (`semantic_undeclared.bng`, `runtime_div_zero.bng`) to show structured error reporting without crashes.

## 3. Common Viva / Q&A Points
- **Why AST Interpreter instead of machine code?** Keeps the execution engine clean, portable, and easy to trace with accurate line/column runtime diagnostics while fulfilling core compiler phases.
- **How are scopes handled?** Using a scope stack in the Semantic Analyzer and Interpreter so local/function variables don't leak or collide across blocks.
- **Key limitations:** No arrays/classes yet, single-line `//` comments only, and standalone Python bridge requires a full Python installation with standard encodings.