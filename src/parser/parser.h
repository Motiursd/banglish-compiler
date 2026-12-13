#ifndef BANGLISH_PARSER_H
#define BANGLISH_PARSER_H

#include "../lexer/token.h"
#include "ast.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct ParseResult {
    std::unique_ptr<ProgramNode> program;
    std::vector<SyntaxError> errors;
};

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens)
        : tokens_(tokens), current_(0) {}

    ParseResult parse() {
        ParseResult result;
        result.program = std::make_unique<ProgramNode>();

        while (!isAtEnd()) {
            StmtPtr stmt = parseStatement();
            if (stmt) {
                result.program->statements.push_back(std::move(stmt));
            }
        }

        result.errors = errors_;
        return result;
    }

private:
    const std::vector<Token>& tokens_;
    size_t current_;
    std::vector<SyntaxError> errors_;

    bool isAtEnd() const {
        return peek().type == TokenType::END_OF_FILE;
    }

    const Token& peek(size_t offset = 0) const {
        if (current_ + offset >= tokens_.size()) {
            return tokens_.back();
        }
        return tokens_[current_ + offset];
    }

    const Token& previous() const {
        if (current_ == 0) return tokens_.front();
        return tokens_[current_ - 1];
    }

    const Token& advance() {
        if (!isAtEnd()) {
            current_++;
        }
        return previous();
    }

    bool check(TokenType type) const {
        if (isAtEnd()) return false;
        return peek().type == type;
    }

    bool match(std::initializer_list<TokenType> types) {
        for (TokenType type : types) {
            if (check(type)) {
                advance();
                return true;
            }
        }
        return false;
    }

    void addError(const Token& tok, const std::string& msg) {
        errors_.push_back(SyntaxError{tok.line, tok.column, msg});
    }

    bool consume(TokenType expected, const std::string& msg) {
        if (check(expected)) {
            advance();
            return true;
        }
        addError(peek(), msg);
        return false;
    }

    // Panic-mode recovery: skip tokens until a statement boundary
    void synchronize() {
        advance();
        while (!isAtEnd()) {
            if (previous().type == TokenType::SEMICOLON) return;

            switch (peek().type) {
                case TokenType::KW_DHORO:
                case TokenType::KW_LIKHO:
                case TokenType::KW_PORO:
                case TokenType::KW_JODI:
                case TokenType::KW_JOTOKKHON:
                case TokenType::KW_KAJ:
                case TokenType::KW_FEROT:
                case TokenType::RBRACE:
                    return;
                default:
                    advance();
                    break;
            }
        }
    }

    // --- Statements ---
    StmtPtr parseStatement() {
        if (match({TokenType::KW_DHORO})) return parseVarDecl();
        if (match({TokenType::KW_LIKHO})) return parsePrintStmt();
        if (match({TokenType::KW_PORO})) return parseInputStmt();
        if (match({TokenType::KW_JODI})) return parseIfStmt();
        if (match({TokenType::KW_JOTOKKHON})) return parseWhileStmt();
        if (match({TokenType::KW_KAJ})) return parseFunctionDecl();
        if (match({TokenType::KW_FEROT})) return parseReturnStmt();
        if (check(TokenType::LBRACE)) return parseBlock();

        if (check(TokenType::IDENTIFIER) && peek(1).type == TokenType::ASSIGN) {
            return parseAssignmentStmt();
        }

        return parseExprStmt();
    }

    StmtPtr parseBlock() {
        Token braceTok = peek();
        if (!consume(TokenType::LBRACE, "Expected '{' to start block")) {
            synchronize();
            return nullptr;
        }

        std::vector<StmtPtr> stmts;
        while (!check(TokenType::RBRACE) && !isAtEnd()) {
            StmtPtr s = parseStatement();
            if (s) {
                stmts.push_back(std::move(s));
            }
        }

        if (!consume(TokenType::RBRACE, "Expected '}' after block")) {
            synchronize();
        }

        return std::make_unique<BlockStmt>(braceTok.line, braceTok.column, std::move(stmts));
    }

    StmtPtr parseVarDecl() {
        Token kwTok = previous();
        if (!check(TokenType::IDENTIFIER)) {
            addError(peek(), "Expected variable name after 'dhoro'");
            synchronize();
            return nullptr;
        }

        Token nameTok = advance();
        ExprPtr init = nullptr;

        if (match({TokenType::ASSIGN})) {
            init = parseExpression();
            if (!init) {
                addError(peek(), "Expected expression after '=' in variable declaration");
                synchronize();
                return nullptr;
            }
        }

        if (!consume(TokenType::SEMICOLON, "Expected ';' after variable declaration")) {
            synchronize();
            return nullptr;
        }

        return std::make_unique<VarDeclStmt>(kwTok.line, kwTok.column, nameTok.lexeme, std::move(init));
    }

    StmtPtr parseAssignmentStmt() {
        Token nameTok = advance(); // IDENTIFIER
        advance(); // '='

        ExprPtr val = parseExpression();
        if (!val) {
            addError(peek(), "Expected expression after '='");
            synchronize();
            return nullptr;
        }

        if (!consume(TokenType::SEMICOLON, "Expected ';' after assignment")) {
            synchronize();
            return nullptr;
        }

        return std::make_unique<AssignStmt>(nameTok.line, nameTok.column, nameTok.lexeme, std::move(val));
    }

    StmtPtr parsePrintStmt() {
        Token kwTok = previous();
        if (!consume(TokenType::LPAREN, "Expected '(' after 'likho'")) {
            synchronize();
            return nullptr;
        }

        std::vector<ExprPtr> exprs;
        if (!check(TokenType::RPAREN)) {
            do {
                ExprPtr e = parseExpression();
                if (!e) {
                    addError(peek(), "Expected expression inside 'likho(...)'");
                    synchronize();
                    return nullptr;
                }
                exprs.push_back(std::move(e));
            } while (match({TokenType::COMMA}));
        }

        if (!consume(TokenType::RPAREN, "Expected ')' after arguments in 'likho'")) {
            synchronize();
            return nullptr;
        }

        if (!consume(TokenType::SEMICOLON, "Expected ';' after 'likho(...)'")) {
            synchronize();
            return nullptr;
        }

        return std::make_unique<PrintStmt>(kwTok.line, kwTok.column, std::move(exprs));
    }

    // Supports both `poro();` and `poro(x);`
    StmtPtr parseInputStmt() {
        Token kwTok = previous();
        if (!consume(TokenType::LPAREN, "Expected '(' after 'poro'")) {
            synchronize();
            return nullptr;
        }

        std::string targetVar;
        if (check(TokenType::IDENTIFIER)) {
            targetVar = advance().lexeme;
        }

        if (!consume(TokenType::RPAREN, "Expected ')' after 'poro'")) {
            synchronize();
            return nullptr;
        }

        if (!consume(TokenType::SEMICOLON, "Expected ';' after 'poro(...)'")) {
            synchronize();
            return nullptr;
        }

        // Represented as an expression statement wrapping InputExpr
        auto inp = std::make_unique<InputExpr>(kwTok.line, kwTok.column, targetVar);
        return std::make_unique<ExprStmt>(kwTok.line, kwTok.column, std::move(inp));
    }

    StmtPtr parseIfStmt() {
        Token kwTok = previous();
        if (!consume(TokenType::LPAREN, "Expected '(' after 'jodi'")) {
            synchronize();
            return nullptr;
        }

        ExprPtr cond = parseExpression();
        if (!cond) {
            addError(peek(), "Expected condition expression inside 'jodi (...)'");
            synchronize();
            return nullptr;
        }

        if (!consume(TokenType::RPAREN, "Expected ')' after condition in 'jodi'")) {
            synchronize();
            return nullptr;
        }

        StmtPtr thenBranch = parseBlock();
        StmtPtr elseBranch = nullptr;

        if (match({TokenType::KW_NAHOLE})) {
            if (check(TokenType::KW_JODI)) {
                advance();
                elseBranch = parseIfStmt();
            } else {
                elseBranch = parseBlock();
            }
        }

        return std::make_unique<IfStmt>(
            kwTok.line, kwTok.column,
            std::move(cond), std::move(thenBranch), std::move(elseBranch)
        );
    }

    StmtPtr parseWhileStmt() {
        Token kwTok = previous();
        if (!consume(TokenType::LPAREN, "Expected '(' after 'jotokkhon'")) {
            synchronize();
            return nullptr;
        }

        ExprPtr cond = parseExpression();
        if (!cond) {
            addError(peek(), "Expected condition expression inside 'jotokkhon (...)'");
            synchronize();
            return nullptr;
        }

        if (!consume(TokenType::RPAREN, "Expected ')' after condition in 'jotokkhon'")) {
            synchronize();
            return nullptr;
        }

        StmtPtr body = parseBlock();
        return std::make_unique<WhileStmt>(kwTok.line, kwTok.column, std::move(cond), std::move(body));
    }

    StmtPtr parseFunctionDecl() {
        Token kwTok = previous();
        if (!check(TokenType::IDENTIFIER)) {
            addError(peek(), "Expected function name after 'kaj'");
            synchronize();
            return nullptr;
        }

        Token nameTok = advance();
        if (!consume(TokenType::LPAREN, "Expected '(' after function name")) {
            synchronize();
            return nullptr;
        }

        std::vector<std::string> params;
        if (!check(TokenType::RPAREN)) {
            do {
                if (!check(TokenType::IDENTIFIER)) {
                    addError(peek(), "Expected parameter name in function definition");
                    synchronize();
                    return nullptr;
                }
                params.push_back(advance().lexeme);
            } while (match({TokenType::COMMA}));
        }

        if (!consume(TokenType::RPAREN, "Expected ')' after function parameters")) {
            synchronize();
            return nullptr;
        }

        StmtPtr body = parseBlock();
        return std::make_unique<FunctionStmt>(
            kwTok.line, kwTok.column,
            nameTok.lexeme, std::move(params), std::move(body)
        );
    }

    StmtPtr parseReturnStmt() {
        Token kwTok = previous();
        ExprPtr val = nullptr;

        if (!check(TokenType::SEMICOLON)) {
            val = parseExpression();
            if (!val) {
                addError(peek(), "Expected return expression after 'ferot'");
                synchronize();
                return nullptr;
            }
        }

        if (!consume(TokenType::SEMICOLON, "Expected ';' after 'ferot'")) {
            synchronize();
            return nullptr;
        }

        return std::make_unique<ReturnStmt>(kwTok.line, kwTok.column, std::move(val));
    }

    StmtPtr parseExprStmt() {
        Token startTok = peek();
        ExprPtr expr = parseExpression();
        if (!expr) {
            addError(startTok, "Unexpected token in statement");
            synchronize();
            return nullptr;
        }

        if (!consume(TokenType::SEMICOLON, "Expected ';' at end of statement")) {
            synchronize();
            return nullptr;
        }

        return std::make_unique<ExprStmt>(startTok.line, startTok.column, std::move(expr));
    }

    // --- Expressions (Precedence climbing via recursive descent) ---
    ExprPtr parseExpression() {
        return parseLogicalOr();
    }

    ExprPtr parseLogicalOr() {
        ExprPtr expr = parseLogicalAnd();
        while (expr && match({TokenType::OR})) {
            Token opTok = previous();
            ExprPtr right = parseLogicalAnd();
            if (!right) {
                addError(opTok, "Expected right-hand expression after '||'");
                return nullptr;
            }
            expr = std::make_unique<BinaryExpr>(
                opTok.line, opTok.column, opTok.lexeme, std::move(expr), std::move(right)
            );
        }
        return expr;
    }

    ExprPtr parseLogicalAnd() {
        ExprPtr expr = parseEquality();
        while (expr && match({TokenType::AND})) {
            Token opTok = previous();
            ExprPtr right = parseEquality();
            if (!right) {
                addError(opTok, "Expected right-hand expression after '&&'");
                return nullptr;
            }
            expr = std::make_unique<BinaryExpr>(
                opTok.line, opTok.column, opTok.lexeme, std::move(expr), std::move(right)
            );
        }
        return expr;
    }

    ExprPtr parseEquality() {
        ExprPtr expr = parseComparison();
        while (expr && match({TokenType::EQ, TokenType::NEQ})) {
            Token opTok = previous();
            ExprPtr right = parseComparison();
            if (!right) {
                addError(opTok, "Expected right-hand expression after '" + opTok.lexeme + "'");
                return nullptr;
            }
            expr = std::make_unique<BinaryExpr>(
                opTok.line, opTok.column, opTok.lexeme, std::move(expr), std::move(right)
            );
        }
        return expr;
    }

    ExprPtr parseComparison() {
        ExprPtr expr = parseTerm();
        while (expr && match({TokenType::LT, TokenType::LTE, TokenType::GT, TokenType::GTE})) {
            Token opTok = previous();
            ExprPtr right = parseTerm();
            if (!right) {
                addError(opTok, "Expected right-hand expression after '" + opTok.lexeme + "'");
                return nullptr;
            }
            expr = std::make_unique<BinaryExpr>(
                opTok.line, opTok.column, opTok.lexeme, std::move(expr), std::move(right)
            );
        }
        return expr;
    }

    ExprPtr parseTerm() {
        ExprPtr expr = parseFactor();
        while (expr && match({TokenType::PLUS, TokenType::MINUS})) {
            Token opTok = previous();
            ExprPtr right = parseFactor();
            if (!right) {
                addError(opTok, "Expected right-hand expression after '" + opTok.lexeme + "'");
                return nullptr;
            }
            expr = std::make_unique<BinaryExpr>(
                opTok.line, opTok.column, opTok.lexeme, std::move(expr), std::move(right)
            );
        }
        return expr;
    }

    ExprPtr parseFactor() {
        ExprPtr expr = parseUnary();
        while (expr && match({TokenType::STAR, TokenType::SLASH, TokenType::PERCENT})) {
            Token opTok = previous();
            ExprPtr right = parseUnary();
            if (!right) {
                addError(opTok, "Expected right-hand expression after '" + opTok.lexeme + "'");
                return nullptr;
            }
            expr = std::make_unique<BinaryExpr>(
                opTok.line, opTok.column, opTok.lexeme, std::move(expr), std::move(right)
            );
        }
        return expr;
    }

    ExprPtr parseUnary() {
        if (match({TokenType::NOT, TokenType::MINUS})) {
            Token opTok = previous();
            ExprPtr operand = parseUnary();
            if (!operand) {
                addError(opTok, "Expected expression after unary '" + opTok.lexeme + "'");
                return nullptr;
            }
            return std::make_unique<UnaryExpr>(
                opTok.line, opTok.column, opTok.lexeme, std::move(operand)
            );
        }
        return parsePrimary();
    }

    ExprPtr parsePrimary() {
        if (match({TokenType::INT_LIT})) {
            Token t = previous();
            return std::make_unique<LiteralExpr>(t.line, t.column, "int", t.lexeme);
        }

        if (match({TokenType::FLOAT_LIT})) {
            Token t = previous();
            return std::make_unique<LiteralExpr>(t.line, t.column, "float", t.lexeme);
        }

        if (match({TokenType::STRING_LIT})) {
            Token t = previous();
            return std::make_unique<LiteralExpr>(t.line, t.column, "string", t.lexeme);
        }

        if (match({TokenType::KW_PORO})) {
            Token t = previous();
            if (!consume(TokenType::LPAREN, "Expected '(' after 'poro'")) {
                return nullptr;
            }
            std::string targetVar;
            if (check(TokenType::IDENTIFIER)) {
                targetVar = advance().lexeme;
            }
            if (!consume(TokenType::RPAREN, "Expected ')' after 'poro'")) {
                return nullptr;
            }
            return std::make_unique<InputExpr>(t.line, t.column, targetVar);
        }

        if (match({TokenType::IDENTIFIER})) {
            Token idTok = previous();

            // Function call: fn(a, b)
            if (match({TokenType::LPAREN})) {
                std::vector<ExprPtr> args;
                if (!check(TokenType::RPAREN)) {
                    do {
                        ExprPtr arg = parseExpression();
                        if (!arg) {
                            addError(peek(), "Expected argument expression in call to '" + idTok.lexeme + "'");
                            return nullptr;
                        }
                        args.push_back(std::move(arg));
                    } while (match({TokenType::COMMA}));
                }
                if (!consume(TokenType::RPAREN, "Expected ')' after arguments")) {
                    return nullptr;
                }
                return std::make_unique<CallExpr>(idTok.line, idTok.column, idTok.lexeme, std::move(args));
            }

            return std::make_unique<VariableExpr>(idTok.line, idTok.column, idTok.lexeme);
        }

        if (match({TokenType::LPAREN})) {
            Token lpTok = previous();
            ExprPtr inner = parseExpression();
            if (!inner) {
                addError(lpTok, "Expected expression inside '(' ... ')'");
                return nullptr;
            }
            if (!consume(TokenType::RPAREN, "Expected ')' after expression")) {
                return nullptr;
            }
            return inner;
        }

        return nullptr;
    }
};

#endif