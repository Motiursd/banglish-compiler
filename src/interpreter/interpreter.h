#ifndef BANGLISH_INTERPRETER_H
#define BANGLISH_INTERPRETER_H

#include "../parser/ast.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

struct RuntimeError {
    int line;
    int column;
    std::string message;
};

struct Value {
    enum class Kind {
        INT,
        FLOAT,
        STRING,
        NIL
    };

    Kind kind = Kind::NIL;
    long long intVal = 0;
    double floatVal = 0.0;
    std::string strVal;

    static Value makeInt(long long v) {
        Value val;
        val.kind = Kind::INT;
        val.intVal = v;
        val.floatVal = static_cast<double>(v);
        return val;
    }

    static Value makeFloat(double v) {
        Value val;
        val.kind = Kind::FLOAT;
        val.floatVal = v;
        return val;
    }

    static Value makeString(std::string s) {
        Value val;
        val.kind = Kind::STRING;
        val.strVal = std::move(s);
        return val;
    }

    static Value makeNil() {
        return Value{};
    }

    bool isNumeric() const {
        return kind == Kind::INT || kind == Kind::FLOAT;
    }

    double asDouble() const {
        if (kind == Kind::FLOAT) return floatVal;
        if (kind == Kind::INT) return static_cast<double>(intVal);
        return 0.0;
    }

    bool isTruthy() const {
        switch (kind) {
            case Kind::NIL: return false;
            case Kind::INT: return intVal != 0;
            case Kind::FLOAT: return floatVal != 0.0;
            case Kind::STRING: return !strVal.empty();
        }
        return false;
    }

    std::string toString() const {
        switch (kind) {
            case Kind::INT: return std::to_string(intVal);
            case Kind::FLOAT: {
                std::ostringstream oss;
                oss << floatVal;
                return oss.str();
            }
            case Kind::STRING: return strVal;
            case Kind::NIL: return "nil";
        }
        return "nil";
    }
};

struct ExecResult {
    std::vector<std::string> outputs;
    std::vector<RuntimeError> errors;
};

class Interpreter {
public:
    explicit Interpreter(const std::vector<std::string>& inputLines = {})
        : inputs_(inputLines), inputIndex_(0) {
        scopes_.emplace_back();
    }

    void setInputs(const std::vector<std::string>& inputLines) {
        inputs_ = inputLines;
        inputIndex_ = 0;
    }

    ExecResult execute(const ProgramNode& program) {
        ExecResult result;
        scopes_.clear();
        scopes_.emplace_back();
        functions_.clear();
        outputs_.clear();
        errors_.clear();

        // Register functions first
        for (const auto& stmt : program.statements) {
            if (auto* fn = dynamic_cast<const FunctionStmt*>(stmt.get())) {
                functions_[fn->name] = fn;
            }
        }

        try {
            for (const auto& stmt : program.statements) {
                if (dynamic_cast<const FunctionStmt*>(stmt.get())) {
                    continue; // already registered
                }
                execStmt(stmt.get());
            }
        } catch (const RuntimeError& err) {
            errors_.push_back(err);
        }

        result.outputs = outputs_;
        result.errors = errors_;
        return result;
    }

private:
    struct ReturnSignal {
        Value value;
        explicit ReturnSignal(Value v) : value(std::move(v)) {}
    };

    std::vector<std::unordered_map<std::string, Value>> scopes_;
    std::unordered_map<std::string, const FunctionStmt*> functions_;
    std::vector<std::string> inputs_;
    size_t inputIndex_ = 0;
    std::vector<std::string> outputs_;
    std::vector<RuntimeError> errors_;

    void pushScope() {
        scopes_.emplace_back();
    }

    void popScope() {
        if (scopes_.size() > 1) {
            scopes_.pop_back();
        }
    }

    void declareVar(const std::string& name, const Value& val) {
        scopes_.back()[name] = val;
    }

    bool assignVar(const std::string& name, const Value& val) {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) {
                found->second = val;
                return true;
            }
        }
        return false;
    }

    Value getVar(const std::string& name, int line, int col) const {
        for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
            auto found = it->find(name);
            if (found != it->end()) {
                return found->second;
            }
        }
        throw RuntimeError{line, col, "Runtime error: undeclared variable '" + name + "'"};
    }

    Value readInputValue(int line, int col) {
        std::string raw;
        if (inputIndex_ < inputs_.size()) {
            raw = inputs_[inputIndex_++];
        } else {
            if (!std::getline(std::cin, raw)) {
                raw = "";
            }
        }

        // Trim leading/trailing spaces
        size_t start = raw.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) {
            return Value::makeString("");
        }
        size_t end = raw.find_last_not_of(" \t\r\n");
        std::string trimmed = raw.substr(start, end - start + 1);

        // Try parsing integer
        char* endPtr = nullptr;
        long long intParsed = std::strtoll(trimmed.c_str(), &endPtr, 10);
        if (endPtr != trimmed.c_str() && *endPtr == '\0') {
            return Value::makeInt(intParsed);
        }

        // Try parsing float
        endPtr = nullptr;
        double floatParsed = std::strtod(trimmed.c_str(), &endPtr);
        if (endPtr != trimmed.c_str() && *endPtr == '\0' && !std::isnan(floatParsed)) {
            return Value::makeFloat(floatParsed);
        }

        (void)line;
        (void)col;
        return Value::makeString(trimmed);
    }

    void execBlock(const BlockStmt* block) {
        if (!block) return;
        pushScope();
        try {
            for (const auto& s : block->statements) {
                execStmt(s.get());
            }
        } catch (...) {
            popScope();
            throw;
        }
        popScope();
    }

    void execStmt(const Stmt* stmt) {
        if (!stmt) return;

        if (auto* block = dynamic_cast<const BlockStmt*>(stmt)) {
            execBlock(block);
        } else if (auto* varDecl = dynamic_cast<const VarDeclStmt*>(stmt)) {
            Value initVal = Value::makeNil();
            if (varDecl->initializer) {
                initVal = evalExpr(varDecl->initializer.get());
            }
            declareVar(varDecl->name, initVal);
        } else if (auto* assign = dynamic_cast<const AssignStmt*>(stmt)) {
            Value rhs = evalExpr(assign->value.get());
            if (!assignVar(assign->name, rhs)) {
                declareVar(assign->name, rhs);
            }
        } else if (auto* printStmt = dynamic_cast<const PrintStmt*>(stmt)) {
            std::ostringstream lineOut;
            for (const auto& e : printStmt->expressions) {
                Value v = evalExpr(e.get());
                lineOut << v.toString();
            }
            outputs_.push_back(lineOut.str());
        } else if (auto* ifStmt = dynamic_cast<const IfStmt*>(stmt)) {
            Value cond = evalExpr(ifStmt->condition.get());
            if (cond.isTruthy()) {
                execStmt(ifStmt->thenBranch.get());
            } else if (ifStmt->elseBranch) {
                execStmt(ifStmt->elseBranch.get());
            }
        } else if (auto* whileStmt = dynamic_cast<const WhileStmt*>(stmt)) {
            while (evalExpr(whileStmt->condition.get()).isTruthy()) {
                execStmt(whileStmt->body.get());
            }
        } else if (auto* retStmt = dynamic_cast<const ReturnStmt*>(stmt)) {
            Value retVal = Value::makeNil();
            if (retStmt->value) {
                retVal = evalExpr(retStmt->value.get());
            }
            throw ReturnSignal(retVal);
        } else if (auto* exprStmt = dynamic_cast<const ExprStmt*>(stmt)) {
            evalExpr(exprStmt->expr.get());
        }
    }

    Value evalExpr(const Expr* expr) {
        if (!expr) return Value::makeNil();

        if (auto* lit = dynamic_cast<const LiteralExpr*>(expr)) {
            if (lit->kind == "int") {
                return Value::makeInt(std::strtoll(lit->rawValue.c_str(), nullptr, 10));
            }
            if (lit->kind == "float") {
                return Value::makeFloat(std::strtod(lit->rawValue.c_str(), nullptr));
            }
            return Value::makeString(lit->rawValue);
        }

        if (auto* varExpr = dynamic_cast<const VariableExpr*>(expr)) {
            return getVar(varExpr->name, varExpr->line, varExpr->column);
        }

        if (auto* inpExpr = dynamic_cast<const InputExpr*>(expr)) {
            Value v = readInputValue(inpExpr->line, inpExpr->column);
            if (!inpExpr->targetVar.empty()) {
                if (!assignVar(inpExpr->targetVar, v)) {
                    declareVar(inpExpr->targetVar, v);
                }
            }
            return v;
        }

        if (auto* unary = dynamic_cast<const UnaryExpr*>(expr)) {
            Value operand = evalExpr(unary->operand.get());
            if (unary->op == "!") {
                return Value::makeInt(operand.isTruthy() ? 0 : 1);
            }
            if (unary->op == "-") {
                if (operand.kind == Value::Kind::INT) {
                    return Value::makeInt(-operand.intVal);
                }
                if (operand.kind == Value::Kind::FLOAT) {
                    return Value::makeFloat(-operand.floatVal);
                }
                throw RuntimeError{unary->line, unary->column, "Unary '-' requires a numeric operand"};
            }
        }

        if (auto* bin = dynamic_cast<const BinaryExpr*>(expr)) {
            if (bin->op == "&&") {
                Value lhs = evalExpr(bin->left.get());
                if (!lhs.isTruthy()) return Value::makeInt(0);
                Value rhs = evalExpr(bin->right.get());
                return Value::makeInt(rhs.isTruthy() ? 1 : 0);
            }

            if (bin->op == "||") {
                Value lhs = evalExpr(bin->left.get());
                if (lhs.isTruthy()) return Value::makeInt(1);
                Value rhs = evalExpr(bin->right.get());
                return Value::makeInt(rhs.isTruthy() ? 1 : 0);
            }

            Value lhs = evalExpr(bin->left.get());
            Value rhs = evalExpr(bin->right.get());

            if (bin->op == "+") {
                if (lhs.kind == Value::Kind::STRING || rhs.kind == Value::Kind::STRING) {
                    return Value::makeString(lhs.toString() + rhs.toString());
                }
                if (lhs.kind == Value::Kind::FLOAT || rhs.kind == Value::Kind::FLOAT) {
                    return Value::makeFloat(lhs.asDouble() + rhs.asDouble());
                }
                return Value::makeInt(lhs.intVal + rhs.intVal);
            }

            if (bin->op == "-") {
                if (lhs.kind == Value::Kind::FLOAT || rhs.kind == Value::Kind::FLOAT) {
                    return Value::makeFloat(lhs.asDouble() - rhs.asDouble());
                }
                return Value::makeInt(lhs.intVal - rhs.intVal);
            }

            if (bin->op == "*") {
                if (lhs.kind == Value::Kind::FLOAT || rhs.kind == Value::Kind::FLOAT) {
                    return Value::makeFloat(lhs.asDouble() * rhs.asDouble());
                }
                return Value::makeInt(lhs.intVal * rhs.intVal);
            }

            if (bin->op == "/") {
                if (rhs.kind == Value::Kind::INT && rhs.intVal == 0) {
                    throw RuntimeError{bin->line, bin->column, "Division by zero"};
                }
                if (rhs.kind == Value::Kind::FLOAT && rhs.floatVal == 0.0) {
                    throw RuntimeError{bin->line, bin->column, "Division by zero"};
                }
                if (lhs.kind == Value::Kind::FLOAT || rhs.kind == Value::Kind::FLOAT) {
                    return Value::makeFloat(lhs.asDouble() / rhs.asDouble());
                }
                return Value::makeInt(lhs.intVal / rhs.intVal);
            }

            if (bin->op == "%") {
                if (rhs.kind == Value::Kind::INT && rhs.intVal == 0) {
                    throw RuntimeError{bin->line, bin->column, "Modulo by zero"};
                }
                return Value::makeInt(lhs.intVal % rhs.intVal);
            }

            if (bin->op == "<" || bin->op == "<=" || bin->op == ">" || bin->op == ">=") {
                bool cmp = false;
                if (lhs.kind == Value::Kind::STRING && rhs.kind == Value::Kind::STRING) {
                    if (bin->op == "<") cmp = lhs.strVal < rhs.strVal;
                    else if (bin->op == "<=") cmp = lhs.strVal <= rhs.strVal;
                    else if (bin->op == ">") cmp = lhs.strVal > rhs.strVal;
                    else if (bin->op == ">=") cmp = lhs.strVal >= rhs.strVal;
                } else {
                    double a = lhs.asDouble();
                    double b = rhs.asDouble();
                    if (bin->op == "<") cmp = a < b;
                    else if (bin->op == "<=") cmp = a <= b;
                    else if (bin->op == ">") cmp = a > b;
                    else if (bin->op == ">=") cmp = a >= b;
                }
                return Value::makeInt(cmp ? 1 : 0);
            }

            if (bin->op == "==" || bin->op == "!=") {
                bool eq = false;
                if (lhs.kind == Value::Kind::STRING && rhs.kind == Value::Kind::STRING) {
                    eq = (lhs.strVal == rhs.strVal);
                } else if (lhs.kind == Value::Kind::NIL || rhs.kind == Value::Kind::NIL) {
                    eq = (lhs.kind == rhs.kind);
                } else {
                    eq = (lhs.asDouble() == rhs.asDouble());
                }
                return Value::makeInt((bin->op == "==") ? (eq ? 1 : 0) : (!eq ? 1 : 0));
            }
        }

        if (auto* call = dynamic_cast<const CallExpr*>(expr)) {
            auto it = functions_.find(call->callee);
            if (it == functions_.end()) {
                throw RuntimeError{call->line, call->column, "Undefined function '" + call->callee + "'"};
            }

            const FunctionStmt* fn = it->second;
            if (call->args.size() != fn->params.size()) {
                throw RuntimeError{
                    call->line, call->column,
                    "Function '" + call->callee + "' expects " + std::to_string(fn->params.size()) +
                    " arguments, got " + std::to_string(call->args.size())
                };
            }

            std::vector<Value> evalArgs;
            evalArgs.reserve(call->args.size());
            for (const auto& arg : call->args) {
                evalArgs.push_back(evalExpr(arg.get()));
            }

            pushScope();
            Value returnValue = Value::makeNil();
            try {
                for (size_t i = 0; i < fn->params.size(); ++i) {
                    declareVar(fn->params[i], evalArgs[i]);
                }
                if (auto* bodyBlock = dynamic_cast<const BlockStmt*>(fn->body.get())) {
                    for (const auto& s : bodyBlock->statements) {
                        execStmt(s.get());
                    }
                } else {
                    execStmt(fn->body.get());
                }
            } catch (const ReturnSignal& sig) {
                returnValue = sig.value;
            } catch (...) {
                popScope();
                throw;
            }
            popScope();
            return returnValue;
        }

        return Value::makeNil();
    }
};

#endif