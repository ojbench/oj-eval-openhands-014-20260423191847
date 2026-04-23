#pragma once
#ifndef PYTHON_INTERPRETER_EVALVISITOR_H
#define PYTHON_INTERPRETER_EVALVISITOR_H


#include "Python3ParserBaseVisitor.h"
#include "BigInt.h"
#include <map>
#include <string>
#include <vector>
#include <variant>
#include <iostream>

struct Value;
using Tuple = std::vector<Value>;
struct Value {
    std::variant<std::monostate, bool, BigInt, double, std::string, Tuple> data;

    Value() : data(std::monostate{}) {}
    Value(bool b) : data(b) {}
    Value(BigInt i) : data(i) {}
    Value(double d) : data(d) {}
    Value(std::string s) : data(s) {}
    Value(Tuple t) : data(t) {}

    bool is_none() const { return std::holds_alternative<std::monostate>(data); }
    bool is_bool() const { return std::holds_alternative<bool>(data); }
    bool is_int() const { return std::holds_alternative<BigInt>(data); }
    bool is_float() const { return std::holds_alternative<double>(data); }
    bool is_str() const { return std::holds_alternative<std::string>(data); }
    bool is_tuple() const { return std::holds_alternative<Tuple>(data); }

    bool as_bool() const {
        if (is_bool()) return std::get<bool>(data);
        if (is_int()) return (bool)std::get<BigInt>(data);
        if (is_float()) return std::get<double>(data) != 0.0;
        if (is_str()) return !std::get<std::string>(data).empty();
        if (is_tuple()) return !std::get<Tuple>(data).empty();
        return false;
    }

    BigInt as_int() const {
        if (is_int()) return std::get<BigInt>(data);
        if (is_bool()) return BigInt(std::get<bool>(data) ? 1 : 0);
        if (is_float()) return BigInt((long long)std::get<double>(data));
        if (is_str()) return BigInt(std::get<std::string>(data));
        return BigInt(0);
    }

    double as_float() const {
        if (is_float()) return std::get<double>(data);
        if (is_int()) return std::get<BigInt>(data).to_double();
        if (is_bool()) return std::get<bool>(data) ? 1.0 : 0.0;
        if (is_str()) return std::stod(std::get<std::string>(data));
        return 0.0;
    }

    std::string as_str() const {
        if (is_str()) return std::get<std::string>(data);
        if (is_bool()) return std::get<bool>(data) ? "True" : "False";
        if (is_int()) return std::get<BigInt>(data).to_string();
        if (is_float()) {
            char buf[64];
            sprintf(buf, "%.6f", std::get<double>(data));
            return std::string(buf);
        }
        if (is_none()) return "None";
        return "";
    }
};

class EvalVisitor : public Python3ParserBaseVisitor {
    struct Scope {
        std::map<std::string, Value> vars;
    };
    std::vector<Scope> scopes;
    std::map<std::string, Python3Parser::FuncdefContext*> functions;

    Value& get_var(const std::string& name) {
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            if (it->vars.count(name)) return it->vars[name];
        }
        return scopes[0].vars[name];
    }

    enum class FlowControl { None, Break, Continue, Return };
    FlowControl flow = FlowControl::None;
    Value return_value;

public:
    EvalVisitor() {
        scopes.push_back(Scope()); // Global scope
    }

    virtual std::any visitFile_input(Python3Parser::File_inputContext *ctx) override;
    virtual std::any visitFuncdef(Python3Parser::FuncdefContext *ctx) override;
    virtual std::any visitStmt(Python3Parser::StmtContext *ctx) override;
    virtual std::any visitSimple_stmt(Python3Parser::Simple_stmtContext *ctx) override;
    virtual std::any visitSmall_stmt(Python3Parser::Small_stmtContext *ctx) override;
    virtual std::any visitExpr_stmt(Python3Parser::Expr_stmtContext *ctx) override;
    virtual std::any visitAugassign(Python3Parser::AugassignContext *ctx) override;
    virtual std::any visitFlow_stmt(Python3Parser::Flow_stmtContext *ctx) override;
    virtual std::any visitBreak_stmt(Python3Parser::Break_stmtContext *ctx) override;
    virtual std::any visitContinue_stmt(Python3Parser::Continue_stmtContext *ctx) override;
    virtual std::any visitReturn_stmt(Python3Parser::Return_stmtContext *ctx) override;
    virtual std::any visitCompound_stmt(Python3Parser::Compound_stmtContext *ctx) override;
    virtual std::any visitIf_stmt(Python3Parser::If_stmtContext *ctx) override;
    virtual std::any visitWhile_stmt(Python3Parser::While_stmtContext *ctx) override;
    virtual std::any visitSuite(Python3Parser::SuiteContext *ctx) override;
    virtual std::any visitTest(Python3Parser::TestContext *ctx) override;
    virtual std::any visitOr_test(Python3Parser::Or_testContext *ctx) override;
    virtual std::any visitAnd_test(Python3Parser::And_testContext *ctx) override;
    virtual std::any visitNot_test(Python3Parser::Not_testContext *ctx) override;
    virtual std::any visitComparison(Python3Parser::ComparisonContext *ctx) override;
    virtual std::any visitArith_expr(Python3Parser::Arith_exprContext *ctx) override;
    virtual std::any visitTerm(Python3Parser::TermContext *ctx) override;
    virtual std::any visitFactor(Python3Parser::FactorContext *ctx) override;
    virtual std::any visitAtom_expr(Python3Parser::Atom_exprContext *ctx) override;
    virtual std::any visitAtom(Python3Parser::AtomContext *ctx) override;
    virtual std::any visitFormat_string(Python3Parser::Format_stringContext *ctx) override;
    virtual std::any visitTestlist(Python3Parser::TestlistContext *ctx) override;
    virtual std::any visitArglist(Python3Parser::ArglistContext *ctx) override;
};


#endif//PYTHON_INTERPRETER_EVALVISITOR_H
