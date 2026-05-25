// =============================================================================
// codegen.h — Three-Address Code (TAC) intermediate code generator interface
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include <sstream>
#include "ast.h"
#include "symbol_table.h"
#include "error_handler.h"

// ---------------------------------------------------------------------------
// TAC Instruction — one three-address code instruction
// Example:  t0 = a + b   →  op="+", result="t0", arg1="a", arg2="b"
//           if a < b goto L1  →  op="if<", arg1="a", arg2="b", result="L1"
//           goto L2           →  op="goto", result="L2"
// ---------------------------------------------------------------------------
struct TACInstr {
    std::string op;       // operator string
    std::string result;   // result / destination
    std::string arg1;
    std::string arg2;

    // Format for output
    std::string toString() const;
};

// ---------------------------------------------------------------------------
// CodeGen — generates a flat list of TAC instructions from the AST
// ---------------------------------------------------------------------------
class CodeGen {
public:
    CodeGen(SymbolTable& symTable, ErrorHandler& err);

    // Generate TAC for a full program
    void generate(const std::vector<StmtPtr>& program);

    // Emit the TAC to stdout
    void print() const;

    // Get raw instructions (for further passes or output to file)
    const std::vector<TACInstr>& instructions() const { return instrs_; }

private:
    // ---- Statement code generation ----
    void genStmt      (Stmt* stmt);
    void genFuncDef   (Stmt* stmt);
    void genBlock     (Stmt* stmt);
    void genVarDecl   (Stmt* stmt);
    void genIf        (Stmt* stmt);
    void genWhile     (Stmt* stmt);
    void genFor       (Stmt* stmt);
    void genReturn    (Stmt* stmt);
    void genInput     (Stmt* stmt);
    void genOutput    (Stmt* stmt);
    void genExprStmt  (Stmt* stmt);

    // ---- Expression code generation — returns result name ----
    std::string genExpr      (Expr* expr);
    std::string genLiteral   (Expr* expr);
    std::string genIdentifier(Expr* expr);
    std::string genBinaryOp  (Expr* expr);
    std::string genUnaryOp   (Expr* expr);
    std::string genAssign    (Expr* expr);
    std::string genCall      (Expr* expr);
    std::string genIncDec    (Expr* expr);

    // ---- TAC emission helpers ----
    void        emit(const std::string& op,
                     const std::string& result,
                     const std::string& arg1 = "",
                     const std::string& arg2 = "");

    std::string newTemp();    // generate t0, t1, t2, …
    std::string newLabel();   // generate L0, L1, L2, …
    void        emitLabel(const std::string& label);

    // ---- State ----
    std::vector<TACInstr> instrs_;
    int                   tempCount_  = 0;
    int                   labelCount_ = 0;
    SymbolTable&          symTable_;
    ErrorHandler&         err_;

    // ---- Break / Continue label stacks ----
    std::vector<std::string> breakLabels_;     // where 'break' should jump
    std::vector<std::string> continueLabels_;  // where 'continue' should jump
};
