#ifndef BANGLISH_SEMANTIC_H
#define BANGLISH_SEMANTIC_H

#include "../parser/ast.h"
#include <string>
#include <unordered_map>
#include <vector>

struct SemanticError {
    int line;
    int column;
    std::string message;
};

enum class VarType {
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_STRING,
    TYPE_UNKNOWN
};

inline std::string varTypeToString(VarType t) {
    switch (t) {
        case VarType::TYPE_INT: return "int";
        case VarType::TYPE_FLOAT: return "float";
        case VarType::TYPE_STRING: return "string";
        default: return "unknown";
    }
}

struct SymbolInfo {
    std::string name;
    VarType type;
    int line;
    int column;
};

struct FunctionInfo {
    std::string name;
    size_t paramCount;
    std::vector<std::string> params;
    int line;
    int column;
};

class SemanticAnalyzer {
public:
    SemanticAnalyzer() {
        // Start with global scope
        scopes_.emplace_back();
    }

    std::vector<SemanticError> analyze(const ProgramNode& program) {
        errors_.clear();
        scopes_.clear();
        scopes_.emplace_back();
        functions_.clear();

        // First pass: register top-level functions so they can be called anywhere
        for (const auto& stmt : program.statements) {
            if (auto* fn = dynamic_cast<const FunctionStmt*>(stmt.get())) {
                registerFunction(*fn);
            }
        }

        // Second pass: analyze all statements
        for (const auto& stmt : program.statements) {
            analyzeStmt(stmt.get());
        }

        return errors_;
    }

private:
    std::vector<std::unordered_map<std::string, SymbolInfo>> scopes_;
    std::unordered_map<std::string, FunctionInfo> functions_;
    std::vector<SemanticError> errors_;

    void pushScope() {
        scopes_.emplace_back();
    }

    void popScope() {
        if (scopes_.size() > 1) {
            scopes_.pop_back();
        }
    }

    void addError(int line, int col, const std::string& msg) {
        errors_.push_back(SemanticError{line, col, msg});
    }

    bool declareVar(const std::string& name, VarType type, int line, int col) {
        auto& currentScope = scopes_.back();
        if (currentScope.find(name) != currentScope.end()) {
            addError(line, col, "Variable '" + name + "' is already declared in this scope");
            return false;
        }
        currentScope[name] = SymbolInfo{name, type, line, col};
        return true;
    }

    const SymbolInfo* lookupVar(const std::string& name) const {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) {
                return &found->second;
            }
        }
        return nullptr;
    }

    void updateVarType(const std::string& name, VarType newType) {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) {
                found->second.type = newType;
                return;
            }
        }
    }

    void registerFunction(const FunctionStmt& fn) {
        if (functions_.find(fn.name) != functions_.end()) {
            addError(fn.line, fn.column, "Function '" + fn.name + "' is already declared");
            return;
        }
        functions_[fn.name] = FunctionInfo{
            fn.name,
            fn.params.size(),
            fn.params,
            fn.line,
            fn.column
        };
    }

    static bool isNumeric(VarType t) {
        return t == VarType::TYPE_INT || t == VarType::TYPE_FLOAT;
    }

    static VarType promoteNumeric(VarType a, VarType b) {
        if (a == VarType::TYPE_UNKNOWN || b == VarType::TYPE_UNKNOWN) {
            return VarType::TYPE_UNKNOWN;
        }
        if (a == VarType::TYPE_FLOAT || b == VarType::TYPE_FLOAT) {
            return VarType::TYPE_FLOAT;
        }
        return VarType::TYPE_INT;
    }

    void analyzeStmt(const Stmt* stmt) {
        if (!stmt) return;

        if (auto* block = dynamic_cast<const BlockStmt*>(stmt)) {
            pushScope();
            for (const auto& s : block->statements) {
                analyzeStmt(s.get());
            }
            popScope();
        } else if (auto* varDecl = dynamic_cast<const VarDeclStmt*>(stmt)) {
            VarType initType = VarType::TYPE_UNKNOWN;
            if (varDecl->initializer) {
                initType = analyzeExpr(varDecl->initializer.get());
            }
            declareVar(varDecl->name, initType, varDecl->line, varDecl->column);
        } else if (auto* assign = dynamic_cast<const AssignStmt*>(stmt)) {
            const SymbolInfo* sym = lookupVar(assign->name);
            VarType rhsType = analyzeExpr(assign->value.get());
            if (!sym) {
                addError(assign->line, assign->column, "Undeclared variable '" + assign->name + "'");
                return;
            }
            if (sym->type != VarType::TYPE_UNKNOWN && rhsType != VarType::TYPE_UNKNOWN) {
                if (isNumeric(sym->type) && rhsType == VarType::TYPE_STRING) {
                    addError(assign->line, assign->column,
                             "Type mismatch: cannot assign string to numeric variable '" + assign->name + "'");
                } else if (sym->type == VarType::TYPE_STRING && isNumeric(rhsType)) {
                    addError(assign->line, assign->column,
                             "Type mismatch: cannot assign numeric value to string variable '" + assign->name + "'");
                }
            }
            if (rhsType != VarType::TYPE_UNKNOWN) {
                updateVarType(assign->name, rhsType);
            }
        } else if (auto* printStmt = dynamic_cast<const PrintStmt*>(stmt)) {
            for (const auto& e : printStmt->expressions) {
                analyzeExpr(e.get());
            }
        } else if (auto* ifStmt = dynamic_cast<const IfStmt*>(stmt)) {
            analyzeExpr(ifStmt->condition.get());
            analyzeStmt(ifStmt->thenBranch.get());
            if (ifStmt->elseBranch) {
                analyzeStmt(ifStmt->elseBranch.get());
            }
        } else if (auto* whileStmt = dynamic_cast<const WhileStmt*>(stmt)) {
            analyzeExpr(whileStmt->condition.get());
            analyzeStmt(whileStmt->body.get());
        } else if (auto* fnStmt = dynamic_cast<const FunctionStmt*>(stmt)) {
            pushScope();
            for (const auto& p : fnStmt->params) {
                declareVar(p, VarType::TYPE_UNKNOWN, fnStmt->line, fnStmt->column);
            }
            if (auto* bodyBlock = dynamic_cast<const BlockStmt*>(fnStmt->body.get())) {
                for (const auto& s : bodyBlock->statements) {
                    analyzeStmt(s.get());
                }
            } else {
                analyzeStmt(fnStmt->body.get());
            }
            popScope();
        } else if (auto* retStmt = dynamic_cast<const ReturnStmt*>(stmt)) {
            if (retStmt->value) {
                analyzeExpr(retStmt->value.get());
            }
        } else if (auto* exprStmt = dynamic_cast<const ExprStmt*>(stmt)) {
            analyzeExpr(exprStmt->expr.get());
        }
    }

    VarType analyzeExpr(const Expr* expr) {
        if (!expr) return VarType::TYPE_UNKNOWN;

        if (auto* lit = dynamic_cast<const LiteralExpr*>(expr)) {
            if (lit->kind == "int") return VarType::TYPE_INT;
            if (lit->kind == "float") return VarType::TYPE_FLOAT;
            if (lit->kind == "string") return VarType::TYPE_STRING;
            return VarType::TYPE_UNKNOWN;
        }

        if (auto* varExpr = dynamic_cast<const VariableExpr*>(expr)) {
            const SymbolInfo* sym = lookupVar(varExpr->name);
            if (!sym) {
                addError(varExpr->line, varExpr->column, "Undeclared variable '" + varExpr->name + "'");
                return VarType::TYPE_UNKNOWN;
            }
            return sym->type;
        }

        if (auto* inpExpr = dynamic_cast<const InputExpr*>(expr)) {
            if (!inpExpr->targetVar.empty()) {
                const SymbolInfo* sym = lookupVar(inpExpr->targetVar);
                if (!sym) {
                    addError(inpExpr->line, inpExpr->column,
                             "Undeclared variable '" + inpExpr->targetVar + "' in poro()");
                }
            }
            return VarType::TYPE_UNKNOWN;
        }

        if (auto* unary = dynamic_cast<const UnaryExpr*>(expr)) {
            VarType opType = analyzeExpr(unary->operand.get());
            if (unary->op == "-") {
                if (opType == VarType::TYPE_STRING) {
                    addError(unary->line, unary->column, "Invalid unary '-' on string");
                    return VarType::TYPE_UNKNOWN;
                }
                return opType;
            }
            if (unary->op == "!") {
                if (opType == VarType::TYPE_STRING) {
                    addError(unary->line, unary->column, "Invalid logical '!' on string");
                    return VarType::TYPE_UNKNOWN;
                }
                return VarType::TYPE_INT;
            }
            return opType;
        }

        if (auto* bin = dynamic_cast<const BinaryExpr*>(expr)) {
            VarType lhs = analyzeExpr(bin->left.get());
            VarType rhs = analyzeExpr(bin->right.get());

            if (bin->op == "+") {
                if (lhs == VarType::TYPE_STRING || rhs == VarType::TYPE_STRING) {
                    return VarType::TYPE_STRING; // string concatenation or mixed print/concat
                }
                return promoteNumeric(lhs, rhs);
            }

            if (bin->op == "-" || bin->op == "*" || bin->op == "/" || bin->op == "%") {
                if (lhs == VarType::TYPE_STRING || rhs == VarType::TYPE_STRING) {
                    addError(bin->line, bin->column,
                             "Type error: operator '" + bin->op + "' cannot be applied to string");
                    return VarType::TYPE_UNKNOWN;
                }
                if (bin->op == "%" && (lhs == VarType::TYPE_FLOAT || rhs == VarType::TYPE_FLOAT)) {
                    addError(bin->line, bin->column,
                             "Type error: modulo '%' requires integer operands");
                    return VarType::TYPE_UNKNOWN;
                }
                return promoteNumeric(lhs, rhs);
            }

            if (bin->op == "<" || bin->op == "<=" || bin->op == ">" || bin->op == ">=") {
                if (lhs == VarType::TYPE_STRING || rhs == VarType::TYPE_STRING) {
                    addError(bin->line, bin->column,
                             "Type error: ordering comparison '" + bin->op + "' is not valid for string");
                }
                return VarType::TYPE_INT;
            }

            if (bin->op == "==" || bin->op == "!=") {
                return VarType::TYPE_INT;
            }

            if (bin->op == "&&" || bin->op == "||") {
                if (lhs == VarType::TYPE_STRING || rhs == VarType::TYPE_STRING) {
                    addError(bin->line, bin->column,
                             "Type error: logical operator '" + bin->op + "' cannot take string");
                }
                return VarType::TYPE_INT;
            }
        }

        if (auto* call = dynamic_cast<const CallExpr*>(expr)) {
            auto it = functions_.find(call->callee);
            if (it == functions_.end()) {
                addError(call->line, call->column, "Undeclared function '" + call->callee + "'");
                for (const auto& arg : call->args) {
                    analyzeExpr(arg.get());
                }
                return VarType::TYPE_UNKNOWN;
            }

            const FunctionInfo& fn = it->second;
            if (call->args.size() != fn.paramCount) {
                addError(call->line, call->column,
                         "Function '" + call->callee + "' expects " + std::to_string(fn.paramCount) +
                         " argument(s), but got " + std::to_string(call->args.size()));
            }

            for (const auto& arg : call->args) {
                analyzeExpr(arg.get());
            }
            return VarType::TYPE_UNKNOWN;
        }

        return VarType::TYPE_UNKNOWN;
    }
};

#endif