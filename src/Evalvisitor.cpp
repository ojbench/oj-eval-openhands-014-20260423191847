
#include "Evalvisitor.h"
#include <cmath>

std::any EvalVisitor::visitFile_input(Python3Parser::File_inputContext *ctx) {
    for (auto stmt : ctx->stmt()) {
        visit(stmt);
    }
    return std::any();
}

std::any EvalVisitor::visitFuncdef(Python3Parser::FuncdefContext *ctx) {
    functions[ctx->NAME()->getText()] = ctx;
    return std::any();
}

std::any EvalVisitor::visitStmt(Python3Parser::StmtContext *ctx) {
    if (ctx->simple_stmt()) return visit(ctx->simple_stmt());
    if (ctx->compound_stmt()) return visit(ctx->compound_stmt());
    return std::any();
}

std::any EvalVisitor::visitSimple_stmt(Python3Parser::Simple_stmtContext *ctx) {
    return visit(ctx->small_stmt());
}

std::any EvalVisitor::visitSmall_stmt(Python3Parser::Small_stmtContext *ctx) {
    if (ctx->expr_stmt()) return visit(ctx->expr_stmt());
    if (ctx->flow_stmt()) return visit(ctx->flow_stmt());
    return std::any();
}

std::any EvalVisitor::visitExpr_stmt(Python3Parser::Expr_stmtContext *ctx) {
    if (ctx->ASSIGN().empty() && !ctx->augassign()) {
        return visit(ctx->testlist(0));
    }
    if (ctx->augassign()) {
        Value lhs = std::any_cast<Value>(visit(ctx->testlist(0)));
        Value rhs = std::any_cast<Value>(visit(ctx->testlist(1)));
        std::string op = ctx->augassign()->getText();
        std::string name = ctx->testlist(0)->getText(); // Simplified
        Value& var = get_var(name);
        if (scopes.size() > 1 && !scopes.back().vars.count(name) && !scopes[0].vars.count(name)) {
            // If it's a new variable in a function, it should be local
            scopes.back().vars[name] = var;
            var = scopes.back().vars[name];
        }
        if (op == "+=") {
            if (var.is_int() && rhs.is_int()) var = Value(var.as_int() + rhs.as_int());
            else if (var.is_str() && rhs.is_str()) var = Value(var.as_str() + rhs.as_str());
            else var = Value(var.as_float() + rhs.as_float());
        } else if (op == "-=") {
            if (var.is_int() && rhs.is_int()) var = Value(var.as_int() - rhs.as_int());
            else var = Value(var.as_float() - rhs.as_float());
        } else if (op == "*=") {
            if (var.is_int() && rhs.is_int()) var = Value(var.as_int() * rhs.as_int());
            else if (var.is_str() && rhs.is_int()) {
                std::string s = "";
                BigInt count = rhs.as_int();
                for (BigInt i = 0; i < count; i = i + 1) s += var.as_str();
                var = Value(s);
            }
            else var = Value(var.as_float() * rhs.as_float());
        } else if (op == "/=") {
            var = Value(var.as_float() / rhs.as_float());
        } else if (op == "//=") {
            var = Value(BigInt::py_divmod(var.as_int(), rhs.as_int()).first);
        } else if (op == "%=") {
            var = Value(BigInt::py_divmod(var.as_int(), rhs.as_int()).second);
        }
        return std::any();
    }
    
    Value val = std::any_cast<Value>(visit(ctx->testlist().back()));
    for (int i = 0; i < (int)ctx->testlist().size() - 1; ++i) {
        auto tl = ctx->testlist(i);
        // Handle multiple assignment like a, b = 1, 2
        if (tl->test().size() > 1) {
            Tuple t = std::get<Tuple>(val.data);
            for (size_t j = 0; j < (int)tl->test().size(); ++j) {
                std::string name = tl->test(j)->getText();
                if (scopes.size() > 1) {
                    scopes.back().vars[name] = t[j];
                } else {
                    scopes[0].vars[name] = t[j];
                }
            }
        } else {
            std::string name = tl->getText();
            if (scopes.size() > 1) {
                scopes.back().vars[name] = val;
            } else {
                scopes[0].vars[name] = val;
            }
        }
    }
    return std::any();
}

std::any EvalVisitor::visitAugassign(Python3Parser::AugassignContext *ctx) {
    return std::any();
}

std::any EvalVisitor::visitFlow_stmt(Python3Parser::Flow_stmtContext *ctx) {
    if (ctx->break_stmt()) return visit(ctx->break_stmt());
    if (ctx->continue_stmt()) return visit(ctx->continue_stmt());
    if (ctx->return_stmt()) return visit(ctx->return_stmt());
    return std::any();
}

std::any EvalVisitor::visitBreak_stmt(Python3Parser::Break_stmtContext *ctx) {
    flow = FlowControl::Break;
    return std::any();
}

std::any EvalVisitor::visitContinue_stmt(Python3Parser::Continue_stmtContext *ctx) {
    flow = FlowControl::Continue;
    return std::any();
}

std::any EvalVisitor::visitReturn_stmt(Python3Parser::Return_stmtContext *ctx) {
    flow = FlowControl::Return;
    if (ctx->testlist()) {
        return_value = std::any_cast<Value>(visit(ctx->testlist()));
    } else {
        return_value = Value();
    }
    return std::any();
}

std::any EvalVisitor::visitCompound_stmt(Python3Parser::Compound_stmtContext *ctx) {
    if (ctx->if_stmt()) return visit(ctx->if_stmt());
    if (ctx->while_stmt()) return visit(ctx->while_stmt());
    if (ctx->funcdef()) return visit(ctx->funcdef());
    return std::any();
}

std::any EvalVisitor::visitIf_stmt(Python3Parser::If_stmtContext *ctx) {
    bool matched = false;
    for (int i = 0; i < ctx->test().size(); ++i) {
        Value cond = std::any_cast<Value>(visit(ctx->test(i)));
        if (cond.as_bool()) {
            visit(ctx->suite(i));
            matched = true;
            break;
        }
    }
    if (!matched && ctx->suite().size() > ctx->test().size()) {
        visit(ctx->suite().back());
    }
    return std::any();
}

std::any EvalVisitor::visitWhile_stmt(Python3Parser::While_stmtContext *ctx) {
    while (std::any_cast<Value>(visit(ctx->test())).as_bool()) {
        visit(ctx->suite());
        if (flow == FlowControl::Break) {
            flow = FlowControl::None;
            break;
        }
        if (flow == FlowControl::Continue) {
            flow = FlowControl::None;
            continue;
        }
        if (flow == FlowControl::Return) break;
    }
    return std::any();
}

std::any EvalVisitor::visitSuite(Python3Parser::SuiteContext *ctx) {
    if (ctx->simple_stmt()) return visit(ctx->simple_stmt());
    for (auto stmt : ctx->stmt()) {
        visit(stmt);
        if (flow != FlowControl::None) break;
    }
    return std::any();
}

std::any EvalVisitor::visitTest(Python3Parser::TestContext *ctx) {
    return visit(ctx->or_test());
}

std::any EvalVisitor::visitOr_test(Python3Parser::Or_testContext *ctx) {
    Value res = std::any_cast<Value>(visit(ctx->and_test(0)));
    if (ctx->and_test().size() > 1) {
        if (res.as_bool()) return res;
        for (int i = 1; i < ctx->and_test().size(); ++i) {
            res = std::any_cast<Value>(visit(ctx->and_test(i)));
            if (res.as_bool()) return res;
        }
    }
    return res;
}

std::any EvalVisitor::visitAnd_test(Python3Parser::And_testContext *ctx) {
    Value res = std::any_cast<Value>(visit(ctx->not_test(0)));
    if (ctx->not_test().size() > 1) {
        if (!res.as_bool()) return res;
        for (int i = 1; i < ctx->not_test().size(); ++i) {
            res = std::any_cast<Value>(visit(ctx->not_test(i)));
            if (!res.as_bool()) return res;
        }
    }
    return res;
}

std::any EvalVisitor::visitNot_test(Python3Parser::Not_testContext *ctx) {
    if (ctx->not_test()) {
        Value val = std::any_cast<Value>(visit(ctx->not_test()));
        return Value(!val.as_bool());
    }
    return visit(ctx->comparison());
}

std::any EvalVisitor::visitComparison(Python3Parser::ComparisonContext *ctx) {
    Value lhs = std::any_cast<Value>(visit(ctx->arith_expr(0)));
    if (ctx->arith_expr().size() > 1) {
        bool res = true;
        for (int i = 0; i < ctx->comp_op().size(); ++i) {
            Value rhs = std::any_cast<Value>(visit(ctx->arith_expr(i + 1)));
            std::string op = ctx->comp_op(i)->getText();
            bool cur;
            if (op == "<") {
                if (lhs.is_str() && rhs.is_str()) cur = lhs.as_str() < rhs.as_str();
                else if (lhs.is_int() && rhs.is_int()) cur = lhs.as_int() < rhs.as_int();
                else cur = lhs.as_float() < rhs.as_float();
            } else if (op == ">") {
                if (lhs.is_str() && rhs.is_str()) cur = lhs.as_str() > rhs.as_str();
                else if (lhs.is_int() && rhs.is_int()) cur = lhs.as_int() > rhs.as_int();
                else cur = lhs.as_float() > rhs.as_float();
            } else if (op == "<=") {
                if (lhs.is_str() && rhs.is_str()) cur = lhs.as_str() <= rhs.as_str();
                else if (lhs.is_int() && rhs.is_int()) cur = lhs.as_int() <= rhs.as_int();
                else cur = lhs.as_float() <= rhs.as_float();
            } else if (op == ">=") {
                if (lhs.is_str() && rhs.is_str()) cur = lhs.as_str() >= rhs.as_str();
                else if (lhs.is_int() && rhs.is_int()) cur = lhs.as_int() >= rhs.as_int();
                else cur = lhs.as_float() >= rhs.as_float();
            } else if (op == "==") {
                if (lhs.is_str() || rhs.is_str()) cur = lhs.as_str() == rhs.as_str();
                else if (lhs.is_int() && rhs.is_int()) cur = lhs.as_int() == rhs.as_int();
                else cur = lhs.as_float() == rhs.as_float();
            } else if (op == "!=") {
                if (lhs.is_str() || rhs.is_str()) cur = lhs.as_str() != rhs.as_str();
                else if (lhs.is_int() && rhs.is_int()) cur = lhs.as_int() != rhs.as_int();
                else cur = lhs.as_float() != rhs.as_float();
            }
            if (!cur) { res = false; break; }
            lhs = rhs;
        }
        return Value(res);
    }
    return lhs;
}

std::any EvalVisitor::visitArith_expr(Python3Parser::Arith_exprContext *ctx) {
    Value res = std::any_cast<Value>(visit(ctx->term(0)));
    for (int i = 0; i < ctx->addorsub_op().size(); ++i) {
        Value rhs = std::any_cast<Value>(visit(ctx->term(i + 1)));
        std::string op = ctx->addorsub_op(i)->getText();
        if (op == "+") {
            if (res.is_str() && rhs.is_str()) res = Value(res.as_str() + rhs.as_str());
            else if (res.is_int() && rhs.is_int()) res = Value(res.as_int() + rhs.as_int());
            else res = Value(res.as_float() + rhs.as_float());
        } else {
            if (res.is_int() && rhs.is_int()) res = Value(res.as_int() - rhs.as_int());
            else res = Value(res.as_float() - rhs.as_float());
        }
    }
    return res;
}

std::any EvalVisitor::visitTerm(Python3Parser::TermContext *ctx) {
    Value res = std::any_cast<Value>(visit(ctx->factor(0)));
    for (int i = 0; i < ctx->muldivmod_op().size(); ++i) {
        Value rhs = std::any_cast<Value>(visit(ctx->factor(i + 1)));
        std::string op = ctx->muldivmod_op(i)->getText();
        if (op == "*") {
            if (res.is_str() && rhs.is_int()) {
                std::string s = "";
                BigInt count = rhs.as_int();
                for (BigInt j = 0; j < count; j = j + 1) s += res.as_str();
                res = Value(s);
            } else if (res.is_int() && rhs.is_int()) res = Value(res.as_int() * rhs.as_int());
            else res = Value(res.as_float() * rhs.as_float());
        } else if (op == "/") {
            res = Value(res.as_float() / rhs.as_float());
        } else if (op == "//") {
            res = Value(BigInt::py_divmod(res.as_int(), rhs.as_int()).first);
        } else if (op == "%") {
            res = Value(BigInt::py_divmod(res.as_int(), rhs.as_int()).second);
        }
    }
    return res;
}

std::any EvalVisitor::visitFactor(Python3Parser::FactorContext *ctx) {
    if (ctx->factor()) {
        Value val = std::any_cast<Value>(visit(ctx->factor()));
        if (ctx->getText()[0] == '-') {
            if (val.is_int()) return Value(-val.as_int());
            return Value(-val.as_float());
        }
        return val;
    }
    return visit(ctx->atom_expr());
}

std::any EvalVisitor::visitAtom_expr(Python3Parser::Atom_exprContext *ctx) {
    Value res = std::any_cast<Value>(visit(ctx->atom()));
    if (ctx->trailer()) {
        auto trailer = ctx->trailer();
        if (trailer->getText()[0] == '(') {
            // Function call
            std::string name = ctx->atom()->getText();
            std::vector<Value> args;
            std::map<std::string, Value> kwargs;
            if (trailer->arglist()) {
                auto arglist = trailer->arglist();
                for (auto arg : arglist->argument()) {
                    if (arg->ASSIGN()) {
                        kwargs[arg->test(0)->getText()] = std::any_cast<Value>(visit(arg->test(1)));
                    } else {
                        args.push_back(std::any_cast<Value>(visit(arg->test(0))));
                    }
                }
            }
            
            if (name == "print") {
                for (size_t i = 0; i < args.size(); ++i) {
                    std::cout << args[i].as_str() << (i == args.size() - 1 ? "" : " ");
                }
                std::cout << std::endl;
                res = Value();
            } else if (name == "int") {
                res = Value(args[0].as_int());
            } else if (name == "float") {
                res = Value(args[0].as_float());
            } else if (name == "str") {
                res = Value(args[0].as_str());
            } else if (name == "bool") {
                res = Value(args[0].as_bool());
            } else if (functions.count(name)) {
                auto func = functions[name];
                Scope new_scope;
                auto params = func->parameters()->typedargslist();
                if (params) {
                    int n_pos = args.size();
                    for (int i = 0; i < n_pos; ++i) {
                        new_scope.vars[params->tfpdef(i)->NAME()->getText()] = args[i];
                    }
                    for (int i = n_pos; i < (int)params->tfpdef().size(); ++i) {
                        std::string p_name = params->tfpdef(i)->NAME()->getText();
                        if (kwargs.count(p_name)) {
                            new_scope.vars[p_name] = kwargs[p_name];
                        } else {
                            // Default value
                            int def_idx = i - ((int)params->tfpdef().size() - (int)params->test().size());
                            new_scope.vars[p_name] = std::any_cast<Value>(visit(params->test(def_idx)));
                        }
                    }
                }
                scopes.push_back(new_scope);
                visit(func->suite());
                scopes.pop_back();
                res = return_value;
                return_value = Value();
                flow = FlowControl::None;
            }
        }
    }
    return res;
}

std::any EvalVisitor::visitAtom(Python3Parser::AtomContext *ctx) {
    if (ctx->NAME()) return get_var(ctx->NAME()->getText());
    if (ctx->NUMBER()) {
        std::string s = ctx->NUMBER()->getText();
        if (s.find('.') != std::string::npos) return Value(std::stod(s));
        return Value(BigInt(s));
    }
    if (!ctx->STRING().empty()) {
        std::string s = "";
        for (auto str : ctx->STRING()) {
            std::string t = str->getText();
            s += t.substr(1, t.size() - 2);
        }
        return Value(s);
    }
    if (ctx->NONE()) return Value();
    if (ctx->TRUE()) return Value(true);
    if (ctx->FALSE()) return Value(false);
    if (ctx->test()) return visit(ctx->test());
    if (ctx->format_string()) return visit(ctx->format_string());
    return Value();
}

std::any EvalVisitor::visitFormat_string(Python3Parser::Format_stringContext *ctx) {
    std::string res = "";
    for (auto child : ctx->children) {
        if (auto terminal = dynamic_cast<antlr4::tree::TerminalNode*>(child)) {
            std::string s = terminal->getText();
            if (s.size() >= 2 && s[0] == 'f') {
                res += s.substr(2, s.size() - 3);
            } else {
                res += s;
            }
        } else if (auto test = dynamic_cast<Python3Parser::TestContext*>(child)) {
            res += std::any_cast<Value>(visit(test)).as_str();
        }
    }
    return Value(res);
}

std::any EvalVisitor::visitTestlist(Python3Parser::TestlistContext *ctx) {
    if (ctx->test().size() == 1) return visit(ctx->test(0));
    Tuple t;
    for (auto test : ctx->test()) {
        t.push_back(std::any_cast<Value>(visit(test)));
    }
    return Value(t);
}

std::any EvalVisitor::visitArglist(Python3Parser::ArglistContext *ctx) {
    return std::any();
}

