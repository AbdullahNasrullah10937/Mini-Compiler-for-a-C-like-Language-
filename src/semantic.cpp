// =============================================================================
// semantic.cpp — Semantic analyser implementation
// =============================================================================
#include "semantic.h"
#include <sstream>

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
SemanticAnalyser::SemanticAnalyser(SymbolTable& symTable, ErrorHandler& err)
    : symTable_(symTable), err_(err) {}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------
void SemanticAnalyser::analyse(const std::vector<StmtPtr>& program) {
    // First pass: register all function signatures so forward calls work
    for (const auto& stmt : program) {
        if (stmt && stmt->kind == StmtKind::FUNCTION_DEF) {
            SymbolInfo info;
            info.name       = stmt->funcName;
            info.kind       = SymbolKind::FUNCTION;
            info.type       = stmt->retType;
            info.returnType = stmt->retType;
            info.line       = stmt->tok.line;
            info.isInitialized = true;
            for (const auto& p : stmt->params) {
                info.paramTypes.push_back(p.type);
                info.paramNames.push_back(p.name);
            }
            if (!symTable_.insert(info)) {
                err_.error("Semantic",
                    "Function '" + stmt->funcName + "' already defined",
                    stmt->tok.line, stmt->tok.column);
            }
        }
    }

    // Second pass: analyse each declaration body
    for (const auto& stmt : program) {
        if (stmt) visitStmt(stmt.get());
    }
}

// ===========================================================================
// Statement visitors
// ===========================================================================
void SemanticAnalyser::visitStmt(Stmt* stmt) {
    if (!stmt) return;
    switch (stmt->kind) {
        case StmtKind::FUNCTION_DEF:  visitFuncDef  (stmt); break;
        case StmtKind::BLOCK:         visitBlock    (stmt); break;
        case StmtKind::VAR_DECL:      visitVarDecl  (stmt); break;
        case StmtKind::IF_STMT:       visitIf       (stmt); break;
        case StmtKind::WHILE_STMT:    visitWhile    (stmt); break;
        case StmtKind::FOR_STMT:      visitFor      (stmt); break;
        case StmtKind::RETURN_STMT:   visitReturn   (stmt); break;
        case StmtKind::INPUT_STMT:    visitInput    (stmt); break;
        case StmtKind::OUTPUT_STMT:   visitOutput   (stmt); break;
        case StmtKind::EXPR_STMT:     visitExprStmt (stmt); break;
        case StmtKind::BREAK_STMT:
        case StmtKind::CONTINUE_STMT:
            if (loopDepth_ == 0)
                err_.error("Semantic",
                    "'" + stmt->tok.lexeme + "' used outside loop",
                    stmt->tok.line, stmt->tok.column);
            break;
        default: break;
    }
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitFuncDef(Stmt* stmt) {
    // Function already registered in first pass — just analyse body
    insideFunc_         = true;
    currentFuncRetType_ = stmt->retType;

    symTable_.enterScope(stmt->funcName);

    // Insert parameters into function scope
    for (const auto& p : stmt->params) {
        SymbolInfo info;
        info.name          = p.name;
        info.type          = p.type;
        info.kind          = SymbolKind::PARAMETER;
        info.line          = p.line;
        info.isInitialized = true;
        if (!symTable_.insert(info)) {
            err_.error("Semantic",
                "Duplicate parameter name '" + p.name + "' in function '" + stmt->funcName + "'",
                p.line, 0);
        }
    }

    if (stmt->funcBody) visitStmt(stmt->funcBody.get());

    symTable_.exitScope();
    insideFunc_         = false;
    currentFuncRetType_ = DataType::VOID;
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitBlock(Stmt* stmt) {
    symTable_.enterScope();
    for (const auto& s : stmt->stmts)
        visitStmt(s.get());
    symTable_.exitScope();
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitVarDecl(Stmt* stmt) {
    // Check for re-declaration in current scope
    if (symTable_.lookupCurrent(stmt->declName)) {
        err_.error("Semantic",
            "Variable '" + stmt->declName + "' already declared in this scope",
            stmt->tok.line, stmt->tok.column);
        return;
    }

    DataType initType = DataType::UNKNOWN;
    if (stmt->initExpr) {
        initType = visitExpr(stmt->initExpr.get());
        // Type compatibility check
        if (initType != DataType::UNKNOWN && initType != stmt->declType) {
            // Allow int → float implicit promotion
            if (!(stmt->declType == DataType::FLOAT && initType == DataType::INT)) {
                err_.error("Semantic",
                    "Cannot initialise '" + dataTypeToString(stmt->declType) +
                    "' variable '" + stmt->declName + "' with '" +
                    dataTypeToString(initType) + "' expression",
                    stmt->tok.line, stmt->tok.column);
            }
        }
    }

    SymbolInfo info;
    info.name          = stmt->declName;
    info.type          = stmt->declType;
    info.kind          = SymbolKind::VARIABLE;
    info.line          = stmt->tok.line;
    info.isInitialized = stmt->initExpr != nullptr;
    symTable_.insert(info);
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitIf(Stmt* stmt) {
    DataType condType = visitExpr(stmt->condition.get());
    if (condType != DataType::BOOL && condType != DataType::INT && condType != DataType::UNKNOWN) {
        err_.warning("Semantic",
            "If condition is of type '" + dataTypeToString(condType) +
            "'; expected bool or int",
            stmt->tok.line, stmt->tok.column);
    }
    if (stmt->thenBranch) visitStmt(stmt->thenBranch.get());
    if (stmt->elseBranch) visitStmt(stmt->elseBranch.get());
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitWhile(Stmt* stmt) {
    DataType condType = visitExpr(stmt->condition.get());
    if (condType != DataType::BOOL && condType != DataType::INT && condType != DataType::UNKNOWN) {
        err_.warning("Semantic",
            "While condition is of type '" + dataTypeToString(condType) + "'",
            stmt->tok.line, stmt->tok.column);
    }
    ++loopDepth_;
    if (stmt->body) visitStmt(stmt->body.get());
    --loopDepth_;
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitFor(Stmt* stmt) {
    symTable_.enterScope("for");
    if (stmt->forInit) visitStmt(stmt->forInit.get());
    if (stmt->forCond) visitExpr(stmt->forCond.get());
    if (stmt->forIncr) visitExpr(stmt->forIncr.get());
    ++loopDepth_;
    if (stmt->body) visitStmt(stmt->body.get());
    --loopDepth_;
    symTable_.exitScope();
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitReturn(Stmt* stmt) {
    if (!insideFunc_) {
        err_.error("Semantic", "'return' outside function",
                   stmt->tok.line, stmt->tok.column);
        return;
    }
    if (stmt->expr) {
        DataType retType = visitExpr(stmt->expr.get());
        if (currentFuncRetType_ == DataType::VOID) {
            err_.error("Semantic",
                "Void function should not return a value",
                stmt->tok.line, stmt->tok.column);
        } else if (retType != DataType::UNKNOWN && retType != currentFuncRetType_) {
            if (!(currentFuncRetType_ == DataType::FLOAT && retType == DataType::INT)) {
                err_.error("Semantic",
                    "Return type mismatch: expected '" +
                    dataTypeToString(currentFuncRetType_) + "', got '" +
                    dataTypeToString(retType) + "'",
                    stmt->tok.line, stmt->tok.column);
            }
        }
    } else if (currentFuncRetType_ != DataType::VOID) {
        err_.error("Semantic",
            "Non-void function must return a value",
            stmt->tok.line, stmt->tok.column);
    }
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitInput(Stmt* stmt) {
    auto sym = symTable_.lookup(stmt->inputVar);
    if (!sym) {
        err_.error("Semantic",
            "Undeclared variable '" + stmt->inputVar + "' in cin statement",
            stmt->tok.line, stmt->tok.column);
    } else {
        symTable_.markInitialized(stmt->inputVar);
        symTable_.markUsed(stmt->inputVar);
    }
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitOutput(Stmt* stmt) {
    if (stmt->outputExpr) visitExpr(stmt->outputExpr.get());
}

// ---------------------------------------------------------------------------
void SemanticAnalyser::visitExprStmt(Stmt* stmt) {
    if (stmt->expr) visitExpr(stmt->expr.get());
}

// ===========================================================================
// Expression visitors — return the DataType of the expression
// ===========================================================================
DataType SemanticAnalyser::visitExpr(Expr* expr) {
    if (!expr) return DataType::UNKNOWN;
    switch (expr->kind) {
        case ExprKind::INT_LIT:
        case ExprKind::FLOAT_LIT:
        case ExprKind::BOOL_LIT:
        case ExprKind::STRING_LIT:  return visitLiteral   (expr);
        case ExprKind::IDENTIFIER:  return visitIdentifier(expr);
        case ExprKind::BINARY_OP:   return visitBinaryOp  (expr);
        case ExprKind::UNARY_OP:    return visitUnaryOp   (expr);
        case ExprKind::ASSIGN:      return visitAssign    (expr);
        case ExprKind::CALL:        return visitCall      (expr);
        case ExprKind::INC_DEC:     return visitIncDec    (expr);
        default:                    return DataType::UNKNOWN;
    }
}

// ---------------------------------------------------------------------------
DataType SemanticAnalyser::visitLiteral(Expr* expr) {
    // evalType was already set by the parser
    return expr->evalType;
}

// ---------------------------------------------------------------------------
DataType SemanticAnalyser::visitIdentifier(Expr* expr) {
    auto sym = symTable_.lookup(expr->name);
    if (!sym) {
        err_.error("Semantic",
            "Undeclared identifier '" + expr->name + "'",
            expr->tok.line, expr->tok.column);
        expr->evalType = DataType::UNKNOWN;
        return DataType::UNKNOWN;
    }
    symTable_.markUsed(expr->name);
    if (!(*sym)->isInitialized) {
        err_.warning("Semantic",
            "Variable '" + expr->name + "' used before initialisation",
            expr->tok.line, expr->tok.column);
    }
    expr->evalType = (*sym)->type;
    return expr->evalType;
}

// ---------------------------------------------------------------------------
DataType SemanticAnalyser::visitBinaryOp(Expr* expr) {
    DataType lhs = visitExpr(expr->left.get());
    DataType rhs = visitExpr(expr->right.get());
    TokenType op = expr->tok.type;

    // Logical operators: both sides must be bool/int
    if (op == TokenType::AMP_AMP || op == TokenType::PIPE_PIPE) {
        if (!isNumeric(lhs) && lhs != DataType::BOOL)
            typeError("Left operand of '" + expr->tok.lexeme +
                "' must be numeric or bool", expr->tok.line, expr->tok.column);
        if (!isNumeric(rhs) && rhs != DataType::BOOL)
            typeError("Right operand of '" + expr->tok.lexeme +
                "' must be numeric or bool", expr->tok.line, expr->tok.column);
        expr->evalType = DataType::BOOL;
        return DataType::BOOL;
    }

    // Relational operators → bool result
    if (op == TokenType::EQ_EQ   || op == TokenType::BANG_EQ ||
        op == TokenType::LESS    || op == TokenType::LESS_EQ  ||
        op == TokenType::GREATER || op == TokenType::GREATER_EQ) {
        if (!isCompatible(lhs, rhs) && lhs != DataType::UNKNOWN && rhs != DataType::UNKNOWN) {
            typeError("Type mismatch in comparison: '" +
                dataTypeToString(lhs) + "' vs '" + dataTypeToString(rhs) + "'",
                expr->tok.line, expr->tok.column);
        }
        expr->evalType = DataType::BOOL;
        return DataType::BOOL;
    }

    // Arithmetic operators
    if (!isNumeric(lhs) && lhs != DataType::UNKNOWN)
        typeError("Left operand of '" + expr->tok.lexeme + "' must be numeric",
                  expr->tok.line, expr->tok.column);
    if (!isNumeric(rhs) && rhs != DataType::UNKNOWN)
        typeError("Right operand of '" + expr->tok.lexeme + "' must be numeric",
                  expr->tok.line, expr->tok.column);

    // Modulo only valid for int operands
    if (op == TokenType::PERCENT &&
        (lhs == DataType::FLOAT || rhs == DataType::FLOAT)) {
        typeError("Operator '%' not valid for float operands",
                  expr->tok.line, expr->tok.column);
    }

    expr->evalType = promoteTypes(lhs, rhs);
    return expr->evalType;
}

// ---------------------------------------------------------------------------
DataType SemanticAnalyser::visitUnaryOp(Expr* expr) {
    DataType operand = visitExpr(expr->left.get());
    TokenType op = expr->tok.type;

    if (op == TokenType::BANG) {
        // Logical not: operand must be bool or int
        if (operand != DataType::BOOL && operand != DataType::INT && operand != DataType::UNKNOWN)
            typeError("Operator '!' applied to non-bool type '" +
                dataTypeToString(operand) + "'", expr->tok.line, expr->tok.column);
        expr->evalType = DataType::BOOL;
        return DataType::BOOL;
    }

    if (op == TokenType::MINUS) {
        if (!isNumeric(operand) && operand != DataType::UNKNOWN)
            typeError("Unary '-' applied to non-numeric type '" +
                dataTypeToString(operand) + "'", expr->tok.line, expr->tok.column);
        expr->evalType = operand;
        return operand;
    }

    expr->evalType = operand;
    return operand;
}

// ---------------------------------------------------------------------------
DataType SemanticAnalyser::visitAssign(Expr* expr) {
    // LHS must be an identifier
    if (!expr->left || expr->left->kind != ExprKind::IDENTIFIER) {
        typeError("Left-hand side of assignment must be an identifier",
                  expr->tok.line, expr->tok.column);
        return DataType::UNKNOWN;
    }

    std::string varName = expr->left->name;
    auto sym = symTable_.lookup(varName);
    if (!sym) {
        err_.error("Semantic",
            "Undeclared variable '" + varName + "'",
            expr->tok.line, expr->tok.column);
        return DataType::UNKNOWN;
    }

    DataType lhsType = (*sym)->type;
    DataType rhsType = visitExpr(expr->right.get());

    // Check compatibility
    if (rhsType != DataType::UNKNOWN && rhsType != lhsType) {
        if (!(lhsType == DataType::FLOAT && rhsType == DataType::INT)) {
            typeError("Cannot assign '" + dataTypeToString(rhsType) +
                "' to variable '" + varName + "' of type '" +
                dataTypeToString(lhsType) + "'",
                expr->tok.line, expr->tok.column);
        }
    }

    // Compound assignment type check
    TokenType op = expr->assignOp;
    if (op != TokenType::ASSIGN) {
        if (!isNumeric(lhsType))
            typeError("Compound assignment '" + tokenTypeToString(op) +
                "' requires numeric operand", expr->tok.line, expr->tok.column);
    }

    symTable_.markInitialized(varName);
    symTable_.markUsed(varName);
    expr->evalType = lhsType;
    return lhsType;
}

// ---------------------------------------------------------------------------
DataType SemanticAnalyser::visitCall(Expr* expr) {
    auto sym = symTable_.lookup(expr->name);
    if (!sym) {
        err_.error("Semantic",
            "Undeclared function '" + expr->name + "'",
            expr->tok.line, expr->tok.column);
        expr->evalType = DataType::UNKNOWN;
        return DataType::UNKNOWN;
    }

    if ((*sym)->kind != SymbolKind::FUNCTION) {
        err_.error("Semantic",
            "'" + expr->name + "' is not a function",
            expr->tok.line, expr->tok.column);
        expr->evalType = DataType::UNKNOWN;
        return DataType::UNKNOWN;
    }

    // Argument count check
    const auto& paramTypes = (*sym)->paramTypes;
    if (expr->args.size() != paramTypes.size()) {
        err_.error("Semantic",
            "Function '" + expr->name + "' called with " +
            std::to_string(expr->args.size()) + " argument(s), but expects " +
            std::to_string(paramTypes.size()),
            expr->tok.line, expr->tok.column);
    }

    // Argument type check
    size_t n = std::min(expr->args.size(), paramTypes.size());
    for (size_t i = 0; i < n; ++i) {
        DataType argType = visitExpr(expr->args[i].get());
        if (argType != DataType::UNKNOWN && argType != paramTypes[i]) {
            if (!(paramTypes[i] == DataType::FLOAT && argType == DataType::INT)) {
                err_.error("Semantic",
                    "Argument " + std::to_string(i + 1) + " of '" + expr->name +
                    "': expected '" + dataTypeToString(paramTypes[i]) +
                    "', got '" + dataTypeToString(argType) + "'",
                    expr->tok.line, expr->tok.column);
            }
        }
    }

    symTable_.markUsed(expr->name);
    expr->evalType = (*sym)->returnType;
    return expr->evalType;
}

// ---------------------------------------------------------------------------
DataType SemanticAnalyser::visitIncDec(Expr* expr) {
    DataType opType = DataType::UNKNOWN;
    if (expr->left) {
        if (expr->left->kind != ExprKind::IDENTIFIER) {
            typeError("Operand of '++/--' must be an identifier",
                      expr->tok.line, expr->tok.column);
        } else {
            opType = visitExpr(expr->left.get());
            if (!isNumeric(opType) && opType != DataType::UNKNOWN)
                typeError("'++/--' requires numeric operand",
                          expr->tok.line, expr->tok.column);
            symTable_.markInitialized(expr->left->name);
        }
    }
    expr->evalType = opType;
    return opType;
}

// ===========================================================================
// Type helpers
// ===========================================================================
bool SemanticAnalyser::isNumeric(DataType dt) const {
    return dt == DataType::INT || dt == DataType::FLOAT;
}

bool SemanticAnalyser::isCompatible(DataType lhs, DataType rhs) const {
    if (lhs == rhs) return true;
    if (isNumeric(lhs) && isNumeric(rhs)) return true;
    return false;
}

DataType SemanticAnalyser::promoteTypes(DataType lhs, DataType rhs) const {
    if (lhs == DataType::UNKNOWN || rhs == DataType::UNKNOWN) return DataType::UNKNOWN;
    if (lhs == DataType::FLOAT || rhs == DataType::FLOAT)     return DataType::FLOAT;
    return DataType::INT;
}

void SemanticAnalyser::typeError(const std::string& msg, int line, int col) {
    err_.error("Semantic", msg, line, col);
}
