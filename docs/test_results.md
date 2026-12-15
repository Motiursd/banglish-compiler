# Test Execution & Verification Log

## Environment
- **OS & Shell:** Windows PowerShell
- **Compiler:** C++17 (`g++` via MinGW)
- **Executable:** `banglish_compiler.exe`

## Valid Test Cases (`tests/valid/`)
| Test File | Purpose / Feature Tested | Expected Behavior | Status |
| :--- | :--- | :--- | :--- |
| `factorial.bng` | `poro()` input & `jotokkhon` loop | Prints factorial of `n` | Verified |
| `fibonacci.bng` | Loop & arithmetic state updates | Prints first `n` Fibonacci terms | Verified |
| `prime.bng` | Modulo `%` & `jodi`/`nahole` branches | Identifies prime vs non-prime | Verified |
| `sum_n.bng` | Iterative accumulation (`+`) | Prints sum from `1` to `n` | Verified |
| `func_call.bng` | `kaj` functions & `ferot` return value | Prints computed function results | Verified |

## Invalid Test Cases (`tests/invalid/`)
| Test File | Error Phase Tested | Expected Diagnostic | Status |
| :--- | :--- | :--- | :--- |
| `lex_error.bng` | Lexical Analysis | Reports invalid symbol / unterminated string with line & col | Verified |
| `syntax_error.bng` | Syntax Analysis | Reports missing `;` / unclosed `{` with line & col | Verified |
| `semantic_undeclared.bng` | Semantic Analysis | Reports undeclared variable with line & col | Verified |
| `semantic_args.bng` | Semantic Analysis | Reports argument count mismatch with line & col | Verified |
| `runtime_div_zero.bng` | Runtime Execution | Reports division by zero without crashing | Verified |