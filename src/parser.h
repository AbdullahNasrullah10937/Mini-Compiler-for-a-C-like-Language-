// =============================================================================
// parser.h — Recursive-descent parser interface
// =============================================================================
#pragma once
#include <vector>
#include <memory>
#include <initializer_list>
#include <string>
#include "token.h"
#include "ast.h"
#include "error_handler.h"

// ---------------------------------------------------------------------------
// Parser — takes a token stream and builds an AST
//
// Grammar (LL(1) / LL(k) recursive descent):
//
//  Program        → TopLevelDecl*  EOF
//  TopLevelDecl   → FunctionDef | VarDecl
//  FunctionDef    → Type IDENTIFIER '(' ParamList ')' Block
//  ParamList      → ( Param ( ',' Param )* )?
//  Param          → Type IDENTIFIER
//  Block          → '{' Stmt* '}'
//  Stmt           → VarDeclStmt | IfStmt | WhileStmt | ForStmt
//                 | ReturnStmt | BreakStmt | ContinueStmt
//                 | InputStmt | OutputStmt | ExprStmt | Block
//  VarDeclStmt    → Type IDENTIFIER ( '=' Expr )? ';'
//  IfStmt         → 'if' '(' Expr ')' Stmt ( 'else' Stmt )?
//  WhileStmt      → 'while' '(' Expr ')' Stmt
//  ForStmt        → 'for' '(' ForInit Expr? ';' Expr? ')' Stmt
//  ForInit        → VarDeclStmt | ExprStmt | ';'
//  ReturnStmt     → 'return' Expr? ';'
//  BreakStmt      → 'break' ';'
//  ContinueStmt   → 'continue' ';'
//  InputStmt      → 'cin' '>>' IDENTIFIER ';'
//  OutputStmt     → 'cout' '<<' Expr ';'
//  ExprStmt       → Expr ';'
//
//  Expr           → Assignment
//  Assignment     → LogOr ( ('='|'+='|'-='|'*='|'/=') Assignment )?
//  LogOr          → LogAnd ( '||' LogAnd )*
//  LogAnd         → Equality ( '&&' Equality )*
//  Equality       → Relational ( ('=='|'!=') Relational )*
//  Relational     → Addition ( ('<'|'>'|'<='|'>=') Addition )*
//  Addition       → Multiply ( ('+'|'-') Multiply )*
//  Multiply       → Unary ( ('*'|'/'|'%') Unary )*
//  Unary          → ('!'|'-'|'++'|'--') Unary | Postfix
//  Postfix        → Primary ( '++'|'--' )?
//  Primary        → INT_LIT | FLOAT_LIT | BOOL_LIT | STRING_LIT
//                 | IDENTIFIER ( '(' ArgList ')' )?
//                 | '(' Expr ')'
//  ArgList        → ( Expr ( ',' Expr )* )?
// ---------------------------------------------------------------------------
class Parser {
public:
    Parser(std::vector<Token> tokens, ErrorHandler& err);

    // Parse the full program; returns list of top-level declarations
    std::vector<StmtPtr> parse();

private:
    // ---- Token navigation helpers ----
    const Token& peek()     const;
    const Token& peekNext() const;
    const Token& previous() const;
    bool         isAtEnd()  const;
    const Token& advance();
    bool         check(TokenType t) const;
    bool         match(TokenType t);
    bool         match(std::initializer_list<TokenType> types);
    const Token& consume(TokenType t, const std::string& msg);

    // ---- Error recovery ----
    void synchronize();
    void consumeUntil(std::initializer_list<TokenType> stops);

    // ---- Top-level parsing ----
    StmtPtr parseTopLevel();
    StmtPtr parseFunctionDef(DataType retType, const Token& nameTok);
    std::vector<Param> parseParamList();

    // ---- Statement parsers ----
    StmtPtr parseStmt();
    StmtPtr parseBlock();
    StmtPtr parseVarDecl(DataType type, const Token& nameTok);
    StmtPtr parseIfStmt();
    StmtPtr parseWhileStmt();
    StmtPtr parseForStmt();
    StmtPtr parseReturnStmt();
    StmtPtr parseBreakStmt();
    StmtPtr parseContinueStmt();
    StmtPtr parseInputStmt();
    StmtPtr parseOutputStmt();
    StmtPtr parseExprStmt();

    // ---- Expression parsers (operator precedence) ----
    ExprPtr parseExpr();
    ExprPtr parseAssignment();
    ExprPtr parseLogOr();
    ExprPtr parseLogAnd();
    ExprPtr parseEquality();
    ExprPtr parseRelational();
    ExprPtr parseAddition();
    ExprPtr parseMultiply();
    ExprPtr parseUnary();
    ExprPtr parsePostfix();
    ExprPtr parsePrimary();
    std::vector<ExprPtr> parseArgList();

    // ---- Type helpers ----
    bool      isTypeName(TokenType t) const;
    DataType  tokenToDataType(TokenType t) const;

    // ---- State ----
    std::vector<Token> tokens_;
    size_t             current_    = 0;
    ErrorHandler&      err_;
    int                loopDepth_  = 0;   // for break/continue validation
    int                funcDepth_  = 0;   // for return validation
};
