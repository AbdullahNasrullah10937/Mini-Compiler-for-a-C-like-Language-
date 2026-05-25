// =============================================================================
// semantic.h — Semantic analyser interface
// =============================================================================
#pragma once
#include "ast.h"
#include "symbol_table.h"
#include "error_handler.h"
#include <vector>
#include <string>

// ---------------------------------------------------------------------------
// SemanticAnalyser — walks the AST, fills in types, populates symbol table,
// enforces semantic rules (type checking, scope, declaration-before-use, …)
// ---------------------------------------------------------------------------
class SemanticAnalyser {
public:
    SemanticAnalyser(SymbolTable& symTable, ErrorHandler& err);

    // Analyse a full program (list of top-level stmts)
    void analyse(const std::vector<StmtPtr>& program);

    // Expose symbol table for downstream phases
    SymbolTable& symbolTable() { return symTable_; }

private:
    // ---- Statement visitors ----
    void visitStmt      (Stmt* stmt);
    void visitFuncDef   (Stmt* stmt);
    void visitBlock     (Stmt* stmt);
    void visitVarDecl   (Stmt* stmt);
    void visitIf        (Stmt* stmt);
    void visitWhile     (Stmt* stmt);
    void visitFor       (Stmt* stmt);
    void visitReturn    (Stmt* stmt);
    void visitInput     (Stmt* stmt);
    void visitOutput    (Stmt* stmt);
    void visitExprStmt  (Stmt* stmt);

    // ---- Expression visitors ----
    DataType visitExpr      (Expr* expr);
    DataType visitLiteral   (Expr* expr);
    DataType visitIdentifier(Expr* expr);
    DataType visitBinaryOp  (Expr* expr);
    DataType visitUnaryOp   (Expr* expr);
    DataType visitAssign    (Expr* expr);
    DataType visitCall      (Expr* expr);
    DataType visitIncDec    (Expr* expr);

    // ---- Type compatibility helpers ----
    bool     isNumeric       (DataType dt) const;
    bool     isCompatible    (DataType lhs, DataType rhs) const;
    DataType promoteTypes    (DataType lhs, DataType rhs) const;

    // ---- Error helpers ----
    void typeError(const std::string& msg, int line, int col);

    // ---- State ----
    SymbolTable&  symTable_;
    ErrorHandler& err_;

    DataType      currentFuncRetType_ = DataType::VOID;
    bool          insideFunc_         = false;
    int           loopDepth_          = 0;
};
