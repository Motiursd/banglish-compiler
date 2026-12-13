#include "lexer/lexer.h"
#include <iostream>
#include <string>

int main() {
    std::string sampleCode = R"(
// Factorial example in Banglish
dhoro n = 5;
dhoro fact = 1;
dhoro i = 1;

jotokkhon (i <= n) {
    fact = fact * i;
    i = i + 1;
}

jodi (fact > 100 && i != 0) {
    likho("Factorial: ", fact);
} nahole {
    likho(3.14);
}
)";

    Lexer lexer(sampleCode);
    LexResult res = lexer.tokenize();

    std::cout << "=== TOKENS ===\n";
    for (const auto& tok : res.tokens) {
        std::cout << "[" << tok.line << ":" << tok.column << "] "
                  << tokenTypeToString(tok.type)
                  << " -> '" << tok.lexeme << "'\n";
    }

    std::cout << "\n=== LEXICAL ERRORS (" << res.errors.size() << ") ===\n";
    for (const auto& err : res.errors) {
        std::cout << "Error [Line " << err.line << ", Col " << err.column
                  << "] (Lexical Error): " << err.message << "\n";
    }

    return 0;
}