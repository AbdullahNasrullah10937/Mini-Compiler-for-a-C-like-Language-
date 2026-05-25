// =============================================================================
// ast.h — Abstract Syntax Tree node definitions
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include <memory>
#include "token.h"
#include "symbol_table.h"

// Forward declarations
struct Expr;
struct Stmt;
using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

// ===========================================================================
// Expression node kinds
// ===========================================================================
enum class ExprKind {
    INT_LIT, FLOAT_LIT, BOOL_LIT, STRING_LIT,
    IDENTIFIER,
    BINARY_OP,
    UNARY_OP,
    ASSIGN,          // id = expr  or  id op= expr
    CALL,            // func(args...)
    INC_DEC          // id++  id--
};

// ===========================================================================
// Statement node kinds
// ===========================================================================
enum class StmtKind {
    BLOCK,
    VAR_DECL,
    EXPR_STMT,
    IF_STMT,
    WHILE_STMT,
    FOR_STMT,
    RETURN_STMT,
    BREAK_STMT,
    CONTINUE_STMT,
    INPUT_STMT,
    OUTPUT_STMT,
    FUNCTION_DEF
};

// ===========================================================================
// Expr — expression node
// ===========================================================================
struct Expr {
    ExprKind    kind;
    Token       tok;            // primary token (operator, literal, id …)
    DataType    evalType = DataType::UNKNOWN;   // filled in by semantic pass

    // Children
    ExprPtr     left;           // binary: LHS, unary: operand
    ExprPtr     right;          // binary: RHS
    std::vector<ExprPtr> args;  // function call arguments
    std::string name;           // identifier / function name
    TokenType   assignOp;       // for compound assignment

    // Literal values
    int         intVal   = 0;
    float       floatVal = 0.0f;
    bool        boolVal  = false;
    std::string strVal;

    explicit Expr(ExprKind k, Token t)
        : kind(k), tok(std::move(t)), assignOp(TokenType::ASSIGN) {}
};

// ===========================================================================
// Parameter — a function parameter (type + name)
// ===========================================================================
struct Param {
    DataType    type;
    std::string name;
    int         line;
};

// ===========================================================================
// Stmt — statement node
// ===========================================================================
struct Stmt {
    StmtKind    kind;
    Token       tok;            // primary token for error reporting

    // VAR_DECL
    DataType    declType = DataType::UNKNOWN;
    std::string declName;
    ExprPtr     initExpr;       // optional initializer

    // EXPR_STMT / RETURN_STMT
    ExprPtr     expr;

    // IF_STMT
    ExprPtr     condition;
    StmtPtr     thenBranch;
    StmtPtr     elseBranch;

    // WHILE_STMT
    // condition  reused
    StmtPtr     body;

    // FOR_STMT
    StmtPtr     forInit;        // init statement (decl or expr-stmt)
    ExprPtr     forCond;
    ExprPtr     forIncr;
    // body reused

    // BLOCK
    std::vector<StmtPtr> stmts;

    // INPUT_STMT
    std::string inputVar;

    // OUTPUT_STMT
    ExprPtr     outputExpr;

    // FUNCTION_DEF
    DataType            retType  = DataType::UNKNOWN;
    std::string         funcName;
    std::vector<Param>  params;
    StmtPtr             funcBody;

    explicit Stmt(StmtKind k, Token t)
        : kind(k), tok(std::move(t)) {}
};
