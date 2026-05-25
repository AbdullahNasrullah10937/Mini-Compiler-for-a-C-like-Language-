// =============================================================================
// codegen.cpp — Three-Address Code generator implementation
// =============================================================================
#include "codegen.h"
#include <iostream>
#include <iomanip>
#include <sstream>

// ---------------------------------------------------------------------------
// TACInstr::toString
// ---------------------------------------------------------------------------
std::string TACInstr::toString() const {
    // --- Special ops (checked first, in priority order) ---
    if (op == "label")      return result + ":";
    if (op == "goto")       return "    goto " + result;
    if (op == "func_begin") return "\nfunc " + result + ":";
    if (op == "func_end")   return "end func " + result + "\n";
    if (op == "return_void")return "    return";
    if (op == "return")     return "    return " + result;
    if (op == "read")       return "    read " + result;
    if (op == "write")      return "    write " + arg1;
    if (op == "param")      return "    param " + arg1;
    if (op == "param_decl") return "    // param: " + result;
    if (op == "call")       return "    " + result + " = call " + arg1 + ", " + arg2;
    if (op == "call_void")  return "    call " + arg1 + ", " + arg2;

    // Conditional jump: iffalse cond goto label
    // emitted as: op="iffalse", arg1=cond, result=label
    if (op == "iffalse")
        return "    if !" + arg1 + " goto " + result;

    // Copy: result = arg1   (op="=", arg1=src, arg2 empty)
    if (op == "=" && arg2.empty())
        return "    " + result + " = " + arg1;

    // Binary: result = arg1 op arg2
    if (!arg1.empty() && !arg2.empty())
        return "    " + result + " = " + arg1 + " " + op + " " + arg2;

    // Unary: result = op arg1
    if (!arg1.empty())
        return "    " + result + " = " + op + arg1;

    // Fallback
    return "    " + result;
}

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
CodeGen::CodeGen(SymbolTable& symTable, ErrorHandler& err)
    : symTable_(symTable), err_(err) {}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
std::string CodeGen::newTemp() {
    return "t" + std::to_string(tempCount_++);
}
std::string CodeGen::newLabel() {
    return "L" + std::to_string(labelCount_++);
}
void CodeGen::emit(const std::string& op,
                   const std::string& result,
                   const std::string& arg1,
                   const std::string& arg2) {
    instrs_.push_back({op, result, arg1, arg2});
}
void CodeGen::emitLabel(const std::string& label) {
    emit("label", label);
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------
void CodeGen::generate(const std::vector<StmtPtr>& program) {
    for (const auto& stmt : program) {
        if (stmt) genStmt(stmt.get());
    }
}

// ===========================================================================
// Statement generators
// ===========================================================================
void CodeGen::genStmt(Stmt* stmt) {
    if (!stmt) return;
    switch (stmt->kind) {
        case StmtKind::FUNCTION_DEF:  genFuncDef (stmt); break;
        case StmtKind::BLOCK:         genBlock   (stmt); break;
        case StmtKind::VAR_DECL:      genVarDecl (stmt); break;
        case StmtKind::IF_STMT:       genIf      (stmt); break;
        case StmtKind::WHILE_STMT:    genWhile   (stmt); break;
        case StmtKind::FOR_STMT:      genFor     (stmt); break;
        case StmtKind::RETURN_STMT:   genReturn  (stmt); break;
        case StmtKind::INPUT_STMT:    genInput   (stmt); break;
        case StmtKind::OUTPUT_STMT:   genOutput  (stmt); break;
        case StmtKind::EXPR_STMT:     genExprStmt(stmt); break;
        case StmtKind::BREAK_STMT:
            if (!breakLabels_.empty())
                emit("goto", breakLabels_.back());
            break;
        case StmtKind::CONTINUE_STMT:
            if (!continueLabels_.empty())
                emit("goto", continueLabels_.back());
            break;
        default: break;
    }
}

void CodeGen::genFuncDef(Stmt* stmt) {
    emit("func_begin", stmt->funcName);
    // Emit param declarations
    for (const auto& p : stmt->params) {
        emit("param_decl", p.name);
    }
    if (stmt->funcBody) genStmt(stmt->funcBody.get());
    emit("func_end", stmt->funcName);
}

void CodeGen::genBlock(Stmt* stmt) {
    for (const auto& s : stmt->stmts) genStmt(s.get());
}

void CodeGen::genVarDecl(Stmt* stmt) {
    if (stmt->initExpr) {
        std::string val = genExpr(stmt->initExpr.get());
        emit("=", stmt->declName, val);
    }
}

void CodeGen::genIf(Stmt* stmt) {
    std::string cond  = genExpr(stmt->condition.get());
    std::string lElse = newLabel();
    std::string lEnd  = newLabel();

    // if !cond goto lElse
    emit("iffalse", lElse, cond);

    if (stmt->thenBranch) genStmt(stmt->thenBranch.get());

    if (stmt->elseBranch) {
        emit("goto", lEnd);
        emitLabel(lElse);
        genStmt(stmt->elseBranch.get());
        emitLabel(lEnd);
    } else {
        emitLabel(lElse);
    }
}

void CodeGen::genWhile(Stmt* stmt) {
    std::string lCond  = newLabel();
    std::string lEnd   = newLabel();

    breakLabels_.push_back(lEnd);
    continueLabels_.push_back(lCond);

    emitLabel(lCond);
    std::string cond = genExpr(stmt->condition.get());
    emit("iffalse", lEnd, cond);

    if (stmt->body) genStmt(stmt->body.get());

    emit("goto", lCond);
    emitLabel(lEnd);

    breakLabels_.pop_back();
    continueLabels_.pop_back();
}

void CodeGen::genFor(Stmt* stmt) {
    std::string lCond = newLabel();
    std::string lIncr = newLabel();
    std::string lEnd  = newLabel();

    if (stmt->forInit) genStmt(stmt->forInit.get());

    // continue jumps to increment, break jumps to end
    breakLabels_.push_back(lEnd);
    continueLabels_.push_back(lIncr);

    emitLabel(lCond);
    if (stmt->forCond) {
        std::string cond = genExpr(stmt->forCond.get());
        emit("iffalse", lEnd, cond);
    }

    if (stmt->body) genStmt(stmt->body.get());

    emitLabel(lIncr);
    if (stmt->forIncr) genExpr(stmt->forIncr.get());

    emit("goto", lCond);
    emitLabel(lEnd);

    breakLabels_.pop_back();
    continueLabels_.pop_back();
}

void CodeGen::genReturn(Stmt* stmt) {
    if (stmt->expr) {
        std::string val = genExpr(stmt->expr.get());
        emit("return", val);
    } else {
        emit("return_void", "");
    }
}

void CodeGen::genInput(Stmt* stmt) {
    emit("read", stmt->inputVar);
}

void CodeGen::genOutput(Stmt* stmt) {
    if (stmt->outputExpr) {
        std::string val = genExpr(stmt->outputExpr.get());
        emit("write", "", val);
    }
}

void CodeGen::genExprStmt(Stmt* stmt) {
    if (stmt->expr) genExpr(stmt->expr.get());
}

// ===========================================================================
// Expression generators — return name of result operand
// ===========================================================================
std::string CodeGen::genExpr(Expr* expr) {
    if (!expr) return "";
    switch (expr->kind) {
        case ExprKind::INT_LIT:
        case ExprKind::FLOAT_LIT:
        case ExprKind::BOOL_LIT:
        case ExprKind::STRING_LIT:  return genLiteral   (expr);
        case ExprKind::IDENTIFIER:  return genIdentifier(expr);
        case ExprKind::BINARY_OP:   return genBinaryOp  (expr);
        case ExprKind::UNARY_OP:    return genUnaryOp   (expr);
        case ExprKind::ASSIGN:      return genAssign    (expr);
        case ExprKind::CALL:        return genCall      (expr);
        case ExprKind::INC_DEC:     return genIncDec    (expr);
        default:                    return "";
    }
}

std::string CodeGen::genLiteral(Expr* expr) {
    switch (expr->kind) {
        case ExprKind::INT_LIT:    return std::to_string(expr->intVal);
        case ExprKind::FLOAT_LIT: {
            std::ostringstream oss;
            oss << expr->floatVal;
            return oss.str();
        }
        case ExprKind::BOOL_LIT:   return expr->boolVal ? "1" : "0";
        case ExprKind::STRING_LIT: return "\"" + expr->strVal + "\"";
        default:                   return "0";
    }
}

std::string CodeGen::genIdentifier(Expr* expr) {
    return expr->name;
}

std::string CodeGen::genBinaryOp(Expr* expr) {
    std::string lhs = genExpr(expr->left.get());
    std::string rhs = genExpr(expr->right.get());
    std::string tmp = newTemp();
    emit(expr->tok.lexeme, tmp, lhs, rhs);
    return tmp;
}

std::string CodeGen::genUnaryOp(Expr* expr) {
    std::string operand = genExpr(expr->left.get());
    std::string tmp     = newTemp();
    emit(expr->tok.lexeme, tmp, operand);
    return tmp;
}

std::string CodeGen::genAssign(Expr* expr) {
    std::string rhs = genExpr(expr->right.get());
    std::string lhs = expr->left->name;

    // Compound assignment: expand  a += b  →  a = a + b
    if (expr->assignOp != TokenType::ASSIGN) {
        std::string tmp = newTemp();
        std::string baseOp;
        switch (expr->assignOp) {
            case TokenType::PLUS_ASSIGN:  baseOp = "+"; break;
            case TokenType::MINUS_ASSIGN: baseOp = "-"; break;
            case TokenType::STAR_ASSIGN:  baseOp = "*"; break;
            case TokenType::SLASH_ASSIGN: baseOp = "/"; break;
            default:                      baseOp = "+"; break;
        }
        emit(baseOp, tmp, lhs, rhs);
        rhs = tmp;
    }
    emit("=", lhs, rhs);
    return lhs;
}

std::string CodeGen::genCall(Expr* expr) {
    // Push arguments
    for (const auto& arg : expr->args) {
        std::string val = genExpr(arg.get());
        emit("param", "", val);
    }
    std::string argCount = std::to_string(expr->args.size());

    // If function returns void
    if (expr->evalType == DataType::VOID) {
        emit("call_void", "", expr->name, argCount);
        return "";
    }
    std::string tmp = newTemp();
    emit("call", tmp, expr->name, argCount);
    return tmp;
}

std::string CodeGen::genIncDec(Expr* expr) {
    bool isPost   = (expr->name == "post");
    bool isInc    = (expr->tok.type == TokenType::PLUS_PLUS);
    std::string var = expr->left->name;
    std::string tmp = newTemp();

    if (isPost) {
        // Save old value first
        emit("=", tmp, var);
        std::string one = "1";
        std::string t2  = newTemp();
        emit(isInc ? "+" : "-", t2, var, one);
        emit("=", var, t2);
        return tmp;   // returns OLD value
    } else {
        // Prefix: modify first
        std::string one = "1";
        emit(isInc ? "+" : "-", tmp, var, one);
        emit("=", var, tmp);
        return var;   // returns NEW value
    }
}

// ---------------------------------------------------------------------------
// print — pretty-print all TAC instructions with ANSI colours
// ---------------------------------------------------------------------------
void CodeGen::print() const {
    // ANSI colour constants (local)
    const char* RESET   = "\033[0m";
    const char* BOLD    = "\033[1m";
    const char* CYAN    = "\033[96m";
    const char* YELLOW  = "\033[93m";
    const char* GREEN   = "\033[92m";
    const char* MAGENTA = "\033[95m";
    const char* WHITE   = "\033[97m";
    const char* BLUE    = "\033[94m";
    const char* DIM     = "\033[2m";

    std::cout << "\n";
    std::cout << BOLD << CYAN
              << "  ╔═════════════════════════════════════════════════════════════════╗\n"
              << "  ║       THREE-ADDRESS CODE  (Intermediate Representation)         ║\n"
              << "  ╚═════════════════════════════════════════════════════════════════╝\n"
              << RESET << "\n";

    for (const auto& instr : instrs_) {
        const std::string& op = instr.op;

        if (op == "func_begin") {
            std::cout << "\n" << BOLD << BLUE
                      << "  ┌─ func " << instr.result << ":\n" << RESET;
        } else if (op == "func_end") {
            std::cout << BOLD << BLUE
                      << "  └─ end func " << instr.result << "\n" << RESET;
        } else if (op == "label") {
            std::cout << CYAN << "  " << instr.result << ":" << RESET << "\n";
        } else if (op == "goto") {
            std::cout << YELLOW << "      goto " << instr.result << RESET << "\n";
        } else if (op == "iffalse") {
            std::cout << YELLOW << "      if !" << instr.arg1
                      << " goto " << instr.result << RESET << "\n";
        } else if (op == "param_decl") {
            std::cout << DIM << "      // param: " << instr.result << RESET << "\n";
        } else if (op == "param") {
            std::cout << MAGENTA << "      param " << instr.arg1 << RESET << "\n";
        } else if (op == "call") {
            std::cout << GREEN << "      " << instr.result << " = call "
                      << instr.arg1 << ", " << instr.arg2 << RESET << "\n";
        } else if (op == "call_void") {
            std::cout << GREEN << "      call " << instr.arg1
                      << ", " << instr.arg2 << RESET << "\n";
        } else if (op == "return") {
            std::cout << MAGENTA << "      return " << instr.result << RESET << "\n";
        } else if (op == "return_void") {
            std::cout << MAGENTA << "      return" << RESET << "\n";
        } else if (op == "read") {
            std::cout << BLUE << "      read " << instr.result << RESET << "\n";
        } else if (op == "write") {
            std::cout << BLUE << "      write " << instr.arg1 << RESET << "\n";
        } else if (op == "=" && instr.arg2.empty()) {
            // copy assignment
            std::cout << WHITE << "      " << instr.result << " = " << instr.arg1 << RESET << "\n";
        } else if (!instr.arg1.empty() && !instr.arg2.empty()) {
            // binary op
            std::cout << WHITE << "      " << instr.result << " = "
                      << instr.arg1 << " " << op << " " << instr.arg2 << RESET << "\n";
        } else if (!instr.arg1.empty()) {
            // unary op
            std::cout << WHITE << "      " << instr.result << " = "
                      << op << instr.arg1 << RESET << "\n";
        } else {
            std::cout << WHITE << "      " << instr.result << RESET << "\n";
        }
    }

    std::cout << "\n  " << CYAN
              << "─────────────────────────────────────────────────────────────────\n"
              << RESET << "\n";
}
