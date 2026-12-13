#include "interpreter/interpreter.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "semantic/semantic.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

static std::string readFileContent(const std::string& path, bool& ok) {
    std::ifstream file(path);
    if (!file.is_open()) {
        ok = false;
        return "";
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    ok = true;
    return ss.str();
}

static std::vector<std::string> readLinesFromFile(const std::string& path, bool& ok) {
    std::ifstream file(path);
    if (!file.is_open()) {
        ok = false;
        return {};
    }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    ok = true;
    return lines;
}

int main(int argc, char* argv[]) {
    std::string sourceFile;
    std::string inputFile;
    bool showTokens = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--tokens") {
            showTokens = true;
        } else if (arg == "--input" && i + 1 < argc) {
            inputFile = argv[++i];
        } else if (!arg.empty() && arg[0] != '-') {
            sourceFile = arg;
        }
    }

    std::string sourceCode;
    if (!sourceFile.empty()) {
        bool ok = false;
        sourceCode = readFileContent(sourceFile, ok);
        if (!ok) {
            std::cerr << "Error: Could not open source file '" << sourceFile << "'\n";
            return 0;
        }
    } else {
        sourceCode = R"(
// Banglish sample program: function + loop + condition
kaj borgo(x) {
    ferot x * x;
}

dhoro n = 4;
dhoro i = 1;
dhoro sum = 0;

jotokkhon (i <= n) {
    sum = sum + borgo(i);
    i = i + 1;
}

jodi (sum > 20) {
    likho("Sum of squares: ", sum);
} nahole {
    likho("Small sum: ", sum);
}
)";
    }

    std::vector<std::string> inputLines;
    if (!inputFile.empty()) {
        bool ok = false;
        inputLines = readLinesFromFile(inputFile, ok);
        if (!ok) {
            std::cerr << "Error: Could not open input file '" << inputFile << "'\n";
            return 0;
        }
    }

    // 1. Lexical Analysis
    Lexer lexer(sourceCode);
    LexResult lexRes = lexer.tokenize();

    if (showTokens) {
        std::cout << "=== TOKENS ===\n";
        for (const auto& tok : lexRes.tokens) {
            std::cout << "[" << tok.line << ":" << tok.column << "] "
                      << tokenTypeToString(tok.type)
                      << " -> '" << tok.lexeme << "'\n";
        }
        std::cout << "\n";
    }

    if (!lexRes.errors.empty()) {
        std::cout << "=== LEXICAL ERRORS ===\n";
        for (const auto& err : lexRes.errors) {
            std::cout << "Error [Line " << err.line << ", Col " << err.column
                      << "] (Lexical Error): " << err.message << "\n";
        }
        return 0;
    }

    // 2. Syntax Analysis
    Parser parser(lexRes.tokens);
    ParseResult parseRes = parser.parse();

    if (!parseRes.errors.empty()) {
        std::cout << "=== SYNTAX ERRORS ===\n";
        for (const auto& err : parseRes.errors) {
            std::cout << "Error [Line " << err.line << ", Col " << err.column
                      << "] (Syntax Error): " << err.message << "\n";
        }
        return 0;
    }

    // 3. Semantic Analysis
    SemanticAnalyzer semantic;
    std::vector<SemanticError> semErrors = semantic.analyze(*parseRes.program);

    if (!semErrors.empty()) {
        std::cout << "=== SEMANTIC ERRORS ===\n";
        for (const auto& err : semErrors) {
            std::cout << "Error [Line " << err.line << ", Col " << err.column
                      << "] (Semantic Error): " << err.message << "\n";
        }
        return 0;
    }

    // 4. Execution
    Interpreter interpreter(inputLines);
    ExecResult execRes = interpreter.execute(*parseRes.program);

    if (!execRes.errors.empty()) {
        std::cout << "=== RUNTIME ERRORS ===\n";
        for (const auto& err : execRes.errors) {
            std::cout << "Error [Line " << err.line << ", Col " << err.column
                      << "] (Runtime Error): " << err.message << "\n";
        }
        return 0;
    }

    std::cout << "=== OUTPUT ===\n";
    for (const auto& line : execRes.outputs) {
        std::cout << line << "\n";
    }

    return 0;
}