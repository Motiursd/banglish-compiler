#ifndef BANGLISH_AST_H
#define BANGLISH_AST_H

#include <memory>
#include <string>
#include <vector>

struct SyntaxError {
    int line;
    int column;
    std::string message;
};

struct ASTNode {
    int line;
    int column;
    ASTNode(int l, int c) : line(l), column(c) {}
    virtual ~ASTNode() = default;
};

using ASTNodePtr = std::unique_ptr<ASTNode>;

// --- Expressions ---
struct Expr : ASTNode {
    using ASTNode::ASTNode;
};
using ExprPtr = std::unique_ptr<Expr>;

struct LiteralExpr : Expr {
    std::string kind; // "int", "float", "string"
    std::string rawValue;
    LiteralExpr(int l, int c, std::string k, std::string val)
        : Expr(l, c), kind(std::move(k)), rawValue(std::move(val)) {}
};

struct VariableExpr : Expr {
    std::string name;
    VariableExpr(int l, int c, std::string n)
        : Expr(l, c), name(std::move(n)) {}
};

struct UnaryExpr : Expr {
    std::string op;
    ExprPtr operand;
    UnaryExpr(int l, int c, std::string o, ExprPtr rhs)
        : Expr(l, c), op(std::move(o)), operand(std::move(rhs)) {}
};

struct BinaryExpr : Expr {
    std::string op;
    ExprPtr left;
    ExprPtr right;
    BinaryExpr(int l, int c, std::string o, ExprPtr lhs, ExprPtr rhs)
        : Expr(l, c), op(std::move(o)), left(std::move(lhs)), right(std::move(rhs)) {}
};

struct CallExpr : Expr {
    std::string callee;
    std::vector<ExprPtr> args;
    CallExpr(int l, int c, std::string fn, std::vector<ExprPtr> arguments)
        : Expr(l, c), callee(std::move(fn)), args(std::move(arguments)) {}
};

struct InputExpr : Expr {
    std::string targetVar; // optional if poro(x) is used, empty if poro()
    InputExpr(int l, int c, std::string var = "")
        : Expr(l, c), targetVar(std::move(var)) {}
};

// --- Statements ---
struct Stmt : ASTNode {
    using ASTNode::ASTNode;
};
using StmtPtr = std::unique_ptr<Stmt>;

struct BlockStmt : Stmt {
    std::vector<StmtPtr> statements;
    BlockStmt(int l, int c, std::vector<StmtPtr> stmts)
        : Stmt(l, c), statements(std::move(stmts)) {}
};

struct VarDeclStmt : Stmt {
    std::string name;
    ExprPtr initializer; // nullptr if no '='
    VarDeclStmt(int l, int c, std::string n, ExprPtr init)
        : Stmt(l, c), name(std::move(n)), initializer(std::move(init)) {}
};

struct AssignStmt : Stmt {
    std::string name;
    ExprPtr value;
    AssignStmt(int l, int c, std::string n, ExprPtr val)
        : Stmt(l, c), name(std::move(n)), value(std::move(val)) {}
};

struct PrintStmt : Stmt {
    std::vector<ExprPtr> expressions;
    PrintStmt(int l, int c, std::vector<ExprPtr> exprs)
        : Stmt(l, c), expressions(std::move(exprs)) {}
};

struct IfStmt : Stmt {
    ExprPtr condition;
    StmtPtr thenBranch;
    StmtPtr elseBranch; // nullptr if no 'nahole'
    IfStmt(int l, int c, ExprPtr cond, StmtPtr thenB, StmtPtr elseB)
        : Stmt(l, c), condition(std::move(cond)),
          thenBranch(std::move(thenB)), elseBranch(std::move(elseB)) {}
};

struct WhileStmt : Stmt {
    ExprPtr condition;
    StmtPtr body;
    WhileStmt(int l, int c, ExprPtr cond, StmtPtr b)
        : Stmt(l, c), condition(std::move(cond)), body(std::move(b)) {}
};

struct FunctionStmt : Stmt {
    std::string name;
    std::vector<std::string> params;
    StmtPtr body; // BlockStmt
    FunctionStmt(int l, int c, std::string n, std::vector<std::string> p, StmtPtr b)
        : Stmt(l, c), name(std::move(n)), params(std::move(p)), body(std::move(b)) {}
};

struct ReturnStmt : Stmt {
    ExprPtr value; // nullptr if bare 'ferot;'
    ReturnStmt(int l, int c, ExprPtr val)
        : Stmt(l, c), value(std::move(val)) {}
};

struct ExprStmt : Stmt {
    ExprPtr expr;
    ExprStmt(int l, int c, ExprPtr e)
        : Stmt(l, c), expr(std::move(e)) {}
};

struct ProgramNode : ASTNode {
    std::vector<StmtPtr> statements;
    ProgramNode() : ASTNode(1, 1) {}
};

#endif