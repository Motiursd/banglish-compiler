#ifndef BANGLISH_TOKEN_H
#define BANGLISH_TOKEN_H

#include <string>

enum class TokenType {
    // Keywords
    KW_DHORO,      // dhoro
    KW_LIKHO,      // likho
    KW_PORO,       // poro
    KW_JODI,       // jodi
    KW_NAHOLE,     // nahole
    KW_JOTOKKHON,  // jotokkhon
    KW_KAJ,        // kaj
    KW_FEROT,      // ferot

    // Literals & Identifiers
    IDENTIFIER,
    INT_LIT,
    FLOAT_LIT,
    STRING_LIT,

    // Arithmetic Operators
    PLUS,          // +
    MINUS,         // -
    STAR,          // *
    SLASH,         // /
    PERCENT,       // %

    // Comparison & Assignment
    ASSIGN,        // =
    EQ,            // ==
    NEQ,           // !=
    LT,            // <
    LTE,           // <=
    GT,            // >
    GTE,           // >=

    // Logical Operators
    AND,           // &&
    OR,            // ||
    NOT,           // !

    // Delimiters
    SEMICOLON,     // ;
    COMMA,         // ,
    LPAREN,        // (
    RPAREN,        // )
    LBRACE,        // {
    RBRACE,        // }

    // Special
    END_OF_FILE,
    INVALID
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int column;
};

struct LexError {
    int line;
    int column;
    std::string message;
};

inline std::string tokenTypeToString(TokenType type) {
    switch (type) {
        case TokenType::KW_DHORO: return "KW_DHORO";
        case TokenType::KW_LIKHO: return "KW_LIKHO";
        case TokenType::KW_PORO: return "KW_PORO";
        case TokenType::KW_JODI: return "KW_JODI";
        case TokenType::KW_NAHOLE: return "KW_NAHOLE";
        case TokenType::KW_JOTOKKHON: return "KW_JOTOKKHON";
        case TokenType::KW_KAJ: return "KW_KAJ";
        case TokenType::KW_FEROT: return "KW_FEROT";
        case TokenType::IDENTIFIER: return "IDENTIFIER";
        case TokenType::INT_LIT: return "INT_LIT";
        case TokenType::FLOAT_LIT: return "FLOAT_LIT";
        case TokenType::STRING_LIT: return "STRING_LIT";
        case TokenType::PLUS: return "PLUS";
        case TokenType::MINUS: return "MINUS";
        case TokenType::STAR: return "STAR";
        case TokenType::SLASH: return "SLASH";
        case TokenType::PERCENT: return "PERCENT";
        case TokenType::ASSIGN: return "ASSIGN";
        case TokenType::EQ: return "EQ";
        case TokenType::NEQ: return "NEQ";
        case TokenType::LT: return "LT";
        case TokenType::LTE: return "LTE";
        case TokenType::GT: return "GT";
        case TokenType::GTE: return "GTE";
        case TokenType::AND: return "AND";
        case TokenType::OR: return "OR";
        case TokenType::NOT: return "NOT";
        case TokenType::SEMICOLON: return "SEMICOLON";
        case TokenType::COMMA: return "COMMA";
        case TokenType::LPAREN: return "LPAREN";
        case TokenType::RPAREN: return "RPAREN";
        case TokenType::LBRACE: return "LBRACE";
        case TokenType::RBRACE: return "RBRACE";
        case TokenType::END_OF_FILE: return "EOF";
        case TokenType::INVALID: return "INVALID";
    }
    return "UNKNOWN";
}

#endif