#ifndef BANGLISH_LEXER_H
#define BANGLISH_LEXER_H

#include "token.h"
#include <cctype>
#include <string>
#include <unordered_map>
#include <vector>

struct LexResult {
    std::vector<Token> tokens;
    std::vector<LexError> errors;
};

class Lexer {
public:
    explicit Lexer(const std::string& source)
        : source_(source), pos_(0), line_(1), column_(1) {
        keywords_ = {
            {"dhoro", TokenType::KW_DHORO},
            {"likho", TokenType::KW_LIKHO},
            {"poro", TokenType::KW_PORO},
            {"jodi", TokenType::KW_JODI},
            {"nahole", TokenType::KW_NAHOLE},
            {"jotokkhon", TokenType::KW_JOTOKKHON},
            {"kaj", TokenType::KW_KAJ},
            {"ferot", TokenType::KW_FEROT}
        };
    }

    LexResult tokenize() {
        LexResult result;

        while (!isAtEnd()) {
            skipWhitespaceAndComments();
            if (isAtEnd()) break;

            int startLine = line_;
            int startCol = column_;
            char c = peek();

            if (isIdentStart(c)) {
                result.tokens.push_back(scanIdentifierOrKeyword(startLine, startCol));
            } else if (std::isdigit(static_cast<unsigned char>(c))) {
                result.tokens.push_back(scanNumber(startLine, startCol));
            } else if (c == '"') {
                Token strTok = scanString(startLine, startCol, result.errors);
                result.tokens.push_back(strTok);
            } else {
                Token symTok = scanOperatorOrDelimiter(startLine, startCol, result.errors);
                if (symTok.type != TokenType::INVALID) {
                    result.tokens.push_back(symTok);
                }
            }
        }

        result.tokens.push_back(Token{TokenType::END_OF_FILE, "EOF", line_, column_});
        return result;
    }

private:
    std::string source_;
    size_t pos_;
    int line_;
    int column_;
    std::unordered_map<std::string, TokenType> keywords_;

    bool isAtEnd() const {
        return pos_ >= source_.size();
    }

    char peek(size_t offset = 0) const {
        if (pos_ + offset >= source_.size()) return '\0';
        return source_[pos_ + offset];
    }

    char advance() {
        if (isAtEnd()) return '\0';
        char c = source_[pos_++];
        if (c == '\n') {
            line_++;
            column_ = 1;
        } else {
            column_++;
        }
        return c;
    }

    bool match(char expected) {
        if (isAtEnd() || source_[pos_] != expected) return false;
        advance();
        return true;
    }

    static bool isIdentStart(char c) {
        unsigned char uc = static_cast<unsigned char>(c);
        return std::isalpha(uc) || c == '_';
    }

    static bool isIdentPart(char c) {
        unsigned char uc = static_cast<unsigned char>(c);
        return std::isalnum(uc) || c == '_';
    }

    void skipWhitespaceAndComments() {
        while (!isAtEnd()) {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                advance();
            } else if (c == '/' && peek(1) == '/') {
                while (!isAtEnd() && peek() != '\n') {
                    advance();
                }
            } else {
                break;
            }
        }
    }

    Token scanIdentifierOrKeyword(int startLine, int startCol) {
        std::string lexeme;
        while (!isAtEnd() && isIdentPart(peek())) {
            lexeme.push_back(advance());
        }
        auto it = keywords_.find(lexeme);
        if (it != keywords_.end()) {
            return Token{it->second, lexeme, startLine, startCol};
        }
        return Token{TokenType::IDENTIFIER, lexeme, startLine, startCol};
    }

    Token scanNumber(int startLine, int startCol) {
        std::string lexeme;
        bool isFloat = false;

        while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
            lexeme.push_back(advance());
        }

        if (!isAtEnd() && peek() == '.' && std::isdigit(static_cast<unsigned char>(peek(1)))) {
            isFloat = true;
            lexeme.push_back(advance()); // '.'
            while (!isAtEnd() && std::isdigit(static_cast<unsigned char>(peek()))) {
                lexeme.push_back(advance());
            }
        }

        TokenType type = isFloat ? TokenType::FLOAT_LIT : TokenType::INT_LIT;
        return Token{type, lexeme, startLine, startCol};
    }

    Token scanString(int startLine, int startCol, std::vector<LexError>& errors) {
        advance(); // opening '"'
        std::string value;
        bool closed = false;

        while (!isAtEnd()) {
            char c = peek();
            if (c == '"') {
                advance(); // closing '"'
                closed = true;
                break;
            }
            if (c == '\n') {
                break;
            }
            if (c == '\\') {
                advance();
                if (isAtEnd()) break;
                char esc = advance();
                switch (esc) {
                    case 'n': value.push_back('\n'); break;
                    case 't': value.push_back('\t'); break;
                    case 'r': value.push_back('\r'); break;
                    case '\\': value.push_back('\\'); break;
                    case '"': value.push_back('"'); break;
                    default:
                        value.push_back(esc);
                        break;
                }
            } else {
                value.push_back(advance());
            }
        }

        if (!closed) {
            errors.push_back(LexError{
                startLine,
                startCol,
                "Unterminated string literal"
            });
            return Token{TokenType::INVALID, value, startLine, startCol};
        }

        return Token{TokenType::STRING_LIT, value, startLine, startCol};
    }

    Token scanOperatorOrDelimiter(int startLine, int startCol, std::vector<LexError>& errors) {
        char c = advance();

        switch (c) {
            case '+': return Token{TokenType::PLUS, "+", startLine, startCol};
            case '-': return Token{TokenType::MINUS, "-", startLine, startCol};
            case '*': return Token{TokenType::STAR, "*", startLine, startCol};
            case '/': return Token{TokenType::SLASH, "/", startLine, startCol};
            case '%': return Token{TokenType::PERCENT, "%", startLine, startCol};
            case ';': return Token{TokenType::SEMICOLON, ";", startLine, startCol};
            case ',': return Token{TokenType::COMMA, ",", startLine, startCol};
            case '(': return Token{TokenType::LPAREN, "(", startLine, startCol};
            case ')': return Token{TokenType::RPAREN, ")", startLine, startCol};
            case '{': return Token{TokenType::LBRACE, "{", startLine, startCol};
            case '}': return Token{TokenType::RBRACE, "}", startLine, startCol};

            case '=':
                if (match('=')) return Token{TokenType::EQ, "==", startLine, startCol};
                return Token{TokenType::ASSIGN, "=", startLine, startCol};

            case '!':
                if (match('=')) return Token{TokenType::NEQ, "!=", startLine, startCol};
                return Token{TokenType::NOT, "!", startLine, startCol};

            case '<':
                if (match('=')) return Token{TokenType::LTE, "<=", startLine, startCol};
                return Token{TokenType::LT, "<", startLine, startCol};

            case '>':
                if (match('=')) return Token{TokenType::GTE, ">=", startLine, startCol};
                return Token{TokenType::GT, ">", startLine, startCol};

            case '&':
                if (match('&')) return Token{TokenType::AND, "&&", startLine, startCol};
                errors.push_back(LexError{startLine, startCol, "Unexpected character '&' (did you mean '&&'?)"});
                return Token{TokenType::INVALID, "&", startLine, startCol};

            case '|':
                if (match('|')) return Token{TokenType::OR, "||", startLine, startCol};
                errors.push_back(LexError{startLine, startCol, "Unexpected character '|' (did you mean '||'?)"});
                return Token{TokenType::INVALID, "|", startLine, startCol};

            default: {
                std::string msg = "Unexpected character '";
                msg.push_back(c);
                msg += "'";
                errors.push_back(LexError{startLine, startCol, msg});
                return Token{TokenType::INVALID, std::string(1, c), startLine, startCol};
            }
        }
    }
};

#endif