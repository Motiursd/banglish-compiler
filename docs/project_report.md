# Project Report: Banglish Compiler

## Student & Course Information
- **Project Title:** Banglish Compiler (A Multi-Stage Compiler & Interpreter for Banglish)
- **Submitted By:** Motiur Rahman
- **Student ID / Roll No:** C243119
- **Semester:** 5th Semester
- **Department:** Department of Computer Science and Engineering (CSE)
- **University:** International Islamic University Chittagong (IIUC)
- **Repository:** `https://github.com/Motiursd/banglish-compiler`

---

## 1. Objective
The objective of this project is to design, implement, and test a complete, multi-stage compiler and interpreter for **Banglish** (Bengali keywords written in the Latin script) using **C++17**. The system translates and executes Banglish source programs through four core compilation phases—Lexical Analysis, Syntax Analysis, Semantic Analysis, and Execution—while providing accurate line/column error diagnostics, a comprehensive test suite of valid and invalid programs, and an interactive browser-based playground interface.

---

## 2. Tools & Technologies Used
- **Core Implementation Language:** C++17 (`g++` / MinGW)
- **Code Editor & Terminal:** Visual Studio Code & PowerShell
- **Version Control & Hosting:** Git & GitHub
- **User Interface (Playground):** HTML5, CSS3, JavaScript (`ui/index.html`) with optional Python HTTP bridge (`ui/server.py`)
- **AI Assistance:** Used for iterative code structuring, edge-case debugging, test case design, and documentation drafting

---

## 3. System Architecture & Compiler Pipeline

The compiler follows a clean, modular four-phase architecture:

```text
Banglish Source Code (.bng)
        │
        ▼
┌───────────────────────────┐
│  1. Lexical Analyzer      │  ──► Token Stream + Line/Column Info
│     (src/lexer/)          │      (Detects unknown chars, unclosed strings)
└───────────────────────────┘
        │
        ▼
┌───────────────────────────┐
│  2. Syntax Analyzer       │  ──► Abstract Syntax Tree (AST)
│     (src/parser/)         │      (Recursive Descent, Operator Precedence)
└───────────────────────────┘
        │
        ▼
┌───────────────────────────┐
│  3. Semantic Analyzer     │  ──► Scoped Symbol Table & Type Verification
│     (src/semantic/)       │      (Undeclared/redeclared vars, arg counts)
└───────────────────────────┘
        │
        ▼
┌───────────────────────────┐
│  4. AST Interpreter       │  ──► Program Output / Runtime Diagnostics
│     (src/interpreter/)    │      (Dynamic execution, poro/likho I/O)
└───────────────────────────┘