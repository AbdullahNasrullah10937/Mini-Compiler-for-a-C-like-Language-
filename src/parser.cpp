// =============================================================================
// parser.cpp — Recursive-descent parser implementation
// =============================================================================
#include "parser.h"
#include <stdexcept>
#include <initializer_list>
#include <iostream>

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
Parser::Parser(std::vector<Token> tokens, ErrorHandler& err)
    : tokens_(std::move(tokens)), err_(err) {}

// ===========================================================================
// Token navigation helpers
// ===========================================================================
const Token& Parser::peek()     const { return tokens_[current_]; }
const Token& Parser::previous() const { return tokens_[current_ - 1]; }
bool         Parser::isAtEnd()  const { return peek().is(TokenType::END_OF_FILE); }

const Token& Parser::peekNext() const {
    if (current_ + 1 < tokens_.size()) return tokens_[current_ + 1];
    return tokens_.back();
}

const Token& Parser::advance() {
    if (!isAtEnd()) ++current_;
    return previous();
}

bool Parser::check(TokenType t) const {
    return !isAtEnd() && peek().type == t;
}

bool Parser::match(TokenType t) {
    if (check(t)) { advance(); return true; }
    return false;
}

bool Parser::match(std::initializer_list<TokenType> types) {
    for (auto t : types) if (match(t)) return true;
    return false;
}

const Token& Parser::consume(TokenType t, const std::string& msg) {
    if (check(t)) return advance();
    err_.error("Parser", msg, peek().line, peek().column);

    std::cout << "\n\033[33m[ERROR RECOVERY] Phrase-level recovery\033[0m\n";
    std::cout << "Expected: " << tokenTypeToString(t) << ", Found: " << tokenTypeToString(peek().type) << " ('" << peek().lexeme << "')\n";

    // Strategy 1: Insert missing token
    if (t == TokenType::SEMICOLON) {
        std::cout << "\033[32m[RECOVERY] Inserting missing token: ';'\033[0m\n";
        // Create static dummy token
        static Token dummySemi(TokenType::SEMICOLON, ";", 0, 0);
        return dummySemi;
    }
    if (t == TokenType::RPAREN) {
        std::cout << "\033[32m[RECOVERY] Inserting missing token: ')'\033[0m\n";
        static Token dummyRParen(TokenType::RPAREN, ")", 0, 0);
        return dummyRParen;
    }
    if (t == TokenType::LPAREN) {
        std::cout << "\033[32m[RECOVERY] Inserting missing token: '('\033[0m\n";
        static Token dummyLParen(TokenType::LPAREN, "(", 0, 0);
        return dummyLParen;
    }
    if (t == TokenType::RBRACE) {
        std::cout << "\033[32m[RECOVERY] Inserting missing token: '}'\033[0m\n";
        static Token dummyRBrace(TokenType::RBRACE, "}", 0, 0);
        return dummyRBrace;
    }

    // Strategy 2: Delete extra token
    if (!isAtEnd() && peekNext().type == t) {
        std::cout << "\033[32m[RECOVERY] Deleting extra token: '" << peek().lexeme << "'\033[0m\n";
        advance(); // Skip current token
        return advance(); // Consume expected token
    }

    // Strategy 3: Replace incorrect token
    std::cout << "\033[32m[RECOVERY] Replacing '" << peek().lexeme << "' with '" << tokenTypeToString(t) << "'\033[0m\n";
    return advance();
}

// ---------------------------------------------------------------------------
// Panic-mode synchronisation — discard until statement boundary
// ---------------------------------------------------------------------------
void Parser::synchronize() {
    std::cout << "\n\033[33m[ERROR RECOVERY] Entering panic mode\033[0m\n";
    std::cout << "[RECOVERY] Discarding error-triggering token: " << tokenTypeToString(peek().type) << " ('" << peek().lexeme << "')\n";
    
    advance(); // Consume the token that caused the error.

    while (!isAtEnd()) {
        if (previous().type == TokenType::SEMICOLON) {
            std::cout << "\033[32m[RECOVERY] Synchronized at: SEMICOLON ';'\033[0m\n";
            return;
        }

        switch (peek().type) {
            case TokenType::KW_INT:
            case TokenType::KW_FLOAT:
            case TokenType::KW_BOOL:
            case TokenType::KW_VOID:
            case TokenType::KW_FOR:
            case TokenType::KW_IF:
            case TokenType::KW_WHILE:
            case TokenType::KW_RETURN:
                std::cout << "\033[32m[RECOVERY] Synchronized at statement boundary keyword: '" << tokenTypeToString(peek().type) << "'\033[0m\n";
                return;
            default:
                break;
        }

        std::cout << "[RECOVERY] Skipping: " << tokenTypeToString(peek().type) << " ('" << peek().lexeme << "')\n";
        advance();
    }
}

void Parser::consumeUntil(std::initializer_list<TokenType> stops) {
    std::cout << "\n\033[33m[ERROR RECOVERY] Synchronizing to matching stops...\033[0m\n";
    while (!isAtEnd()) {
        for (auto s : stops) {
            if (peek().type == s) {
                std::cout << "\033[32m[RECOVERY] Synchronized at stop token: " << tokenTypeToString(s) << "\033[0m\n";
                return;
            }
        }
        std::cout << "[RECOVERY] Skipping: " << tokenTypeToString(peek().type) << " ('" << peek().lexeme << "')\n";
        advance();
    }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
bool Parser::isTypeName(TokenType t) const {
    return t == TokenType::KW_INT   || t == TokenType::KW_FLOAT ||
           t == TokenType::KW_BOOL  || t == TokenType::KW_VOID;
}

DataType Parser::tokenToDataType(TokenType t) const {
    switch (t) {
        case TokenType::KW_INT:   return DataType::INT;
        case TokenType::KW_FLOAT: return DataType::FLOAT;
        case TokenType::KW_BOOL:  return DataType::BOOL;
        case TokenType::KW_VOID:  return DataType::VOID;
        default:                  return DataType::UNKNOWN;
    }
}

// ===========================================================================
// Top-level parsing
// ===========================================================================
std::vector<StmtPtr> Parser::parse() {
    std::vector<StmtPtr> program;
    while (!isAtEnd()) {
        try {
            auto decl = parseTopLevel();
            if (decl) program.push_back(std::move(decl));
        } catch (const std::runtime_error&) {
            synchronize();
        }
    }
    return program;
}

StmtPtr Parser::parseTopLevel() {
    // Expect either a function definition or a global variable declaration
    if (!isTypeName(peek().type)) {
        err_.error("Parser",
            "Expected type name at top level, got '" + peek().lexeme + "'",
            peek().line, peek().column);
        synchronize();
        return nullptr;
    }

    Token typeTok = advance();
    DataType dtype = tokenToDataType(typeTok.type);

    if (!check(TokenType::IDENTIFIER)) {
        err_.error("Parser",
            "Expected identifier after type '" + typeTok.lexeme + "'",
            peek().line, peek().column);
        synchronize();
        return nullptr;
    }
    Token nameTok = advance();

    // If next is '(' → function definition
    if (check(TokenType::LPAREN)) {
        return parseFunctionDef(dtype, nameTok);
    }

    // Otherwise → global variable declaration
    return parseVarDecl(dtype, nameTok);
}

// ---------------------------------------------------------------------------
// Function definition
// ---------------------------------------------------------------------------
StmtPtr Parser::parseFunctionDef(DataType retType, const Token& nameTok) {
    auto stmt       = std::make_unique<Stmt>(StmtKind::FUNCTION_DEF, nameTok);
    stmt->retType   = retType;
    stmt->funcName  = nameTok.lexeme;

    consume(TokenType::LPAREN, "Expected '(' after function name");
    stmt->params = parseParamList();
    consume(TokenType::RPAREN, "Expected ')' after parameters");

    ++funcDepth_;
    stmt->funcBody = parseBlock();
    --funcDepth_;

    return stmt;
}

std::vector<Param> Parser::parseParamList() {
    std::vector<Param> params;
    if (check(TokenType::RPAREN)) return params;   // empty

    do {
        if (!isTypeName(peek().type)) {
            err_.error("Parser",
                "Expected parameter type, got '" + peek().lexeme + "'",
                peek().line, peek().column);
            break;
        }
        Token typeTok = advance();
        DataType dtype = tokenToDataType(typeTok.type);

        std::string name;
        int line = peek().line;
        if (check(TokenType::IDENTIFIER)) {
            name = advance().lexeme;
        } else {
            err_.error("Parser", "Expected parameter name", peek().line, peek().column);
            name = "__param_" + std::to_string(params.size());
        }
        params.push_back({dtype, name, line});
    } while (match(TokenType::COMMA));

    return params;
}

// ===========================================================================
// Statement parsing
// ===========================================================================
StmtPtr Parser::parseStmt() {
    try {
        if (check(TokenType::LBRACE))    return parseBlock();
        if (check(TokenType::KW_IF))     return parseIfStmt();
        if (check(TokenType::KW_WHILE))  return parseWhileStmt();
        if (check(TokenType::KW_FOR))    return parseForStmt();
        if (check(TokenType::KW_RETURN)) return parseReturnStmt();
        if (check(TokenType::KW_BREAK))  return parseBreakStmt();
        if (check(TokenType::KW_CONTINUE)) return parseContinueStmt();
        if (check(TokenType::KW_CIN))    return parseInputStmt();
        if (check(TokenType::KW_COUT))   return parseOutputStmt();

        // Variable declaration: type identifier ...
        if (isTypeName(peek().type) && peekNext().type == TokenType::IDENTIFIER) {
            Token typeTok = advance();
            Token nameTok = advance();
            return parseVarDecl(tokenToDataType(typeTok.type), nameTok);
        }

        return parseExprStmt();
    } catch (const std::runtime_error&) {
        synchronize();
        return nullptr;
    }
}

StmtPtr Parser::parseBlock() {
    Token brace = consume(TokenType::LBRACE, "Expected '{'");
    auto stmt   = std::make_unique<Stmt>(StmtKind::BLOCK, brace);

    while (!check(TokenType::RBRACE) && !isAtEnd()) {
        auto s = parseStmt();
        if (s) stmt->stmts.push_back(std::move(s));
    }
    consume(TokenType::RBRACE, "Expected '}' to close block");
    return stmt;
}

StmtPtr Parser::parseVarDecl(DataType type, const Token& nameTok) {
    auto stmt      = std::make_unique<Stmt>(StmtKind::VAR_DECL, nameTok);
    stmt->declType = type;
    stmt->declName = nameTok.lexeme;

    if (match(TokenType::ASSIGN)) {
        stmt->initExpr = parseExpr();
    }
    consume(TokenType::SEMICOLON, "Expected ';' after variable declaration");
    return stmt;
}

StmtPtr Parser::parseIfStmt() {
    Token ifTok = advance();   // consume 'if'
    auto stmt   = std::make_unique<Stmt>(StmtKind::IF_STMT, ifTok);

    consume(TokenType::LPAREN, "Expected '(' after 'if'");
    stmt->condition = parseExpr();
    consume(TokenType::RPAREN, "Expected ')' after if condition");

    stmt->thenBranch = parseStmt();

    if (match(TokenType::KW_ELSE)) {
        stmt->elseBranch = parseStmt();
    }
    return stmt;
}

StmtPtr Parser::parseWhileStmt() {
    Token wTok = advance();   // consume 'while'
    auto stmt  = std::make_unique<Stmt>(StmtKind::WHILE_STMT, wTok);

    consume(TokenType::LPAREN, "Expected '(' after 'while'");
    stmt->condition = parseExpr();
    consume(TokenType::RPAREN, "Expected ')' after while condition");

    ++loopDepth_;
    stmt->body = parseStmt();
    --loopDepth_;
    return stmt;
}

StmtPtr Parser::parseForStmt() {
    Token fTok = advance();   // consume 'for'
    auto stmt  = std::make_unique<Stmt>(StmtKind::FOR_STMT, fTok);

    consume(TokenType::LPAREN, "Expected '(' after 'for'");

    // Init: var decl, expr-stmt, or empty ';'
    if (check(TokenType::SEMICOLON)) {
        advance();   // empty init
    } else if (isTypeName(peek().type) && peekNext().type == TokenType::IDENTIFIER) {
        Token typeTok = advance();
        Token nameTok = advance();
        stmt->forInit = parseVarDecl(tokenToDataType(typeTok.type), nameTok);
    } else {
        stmt->forInit = parseExprStmt();
    }

    // Condition
    if (!check(TokenType::SEMICOLON)) {
        stmt->forCond = parseExpr();
    }
    consume(TokenType::SEMICOLON, "Expected ';' in for-loop");

    // Increment
    if (!check(TokenType::RPAREN)) {
        stmt->forIncr = parseExpr();
    }
    consume(TokenType::RPAREN, "Expected ')' after for-loop header");

    ++loopDepth_;
    stmt->body = parseStmt();
    --loopDepth_;
    return stmt;
}

StmtPtr Parser::parseReturnStmt() {
    Token retTok = advance();   // consume 'return'
    auto stmt    = std::make_unique<Stmt>(StmtKind::RETURN_STMT, retTok);

    if (funcDepth_ == 0) {
        err_.error("Parser", "'return' outside function", retTok.line, retTok.column);
    }

    if (!check(TokenType::SEMICOLON)) {
        stmt->expr = parseExpr();
    }
    consume(TokenType::SEMICOLON, "Expected ';' after return statement");
    return stmt;
}

StmtPtr Parser::parseBreakStmt() {
    Token tok = advance();
    auto stmt = std::make_unique<Stmt>(StmtKind::BREAK_STMT, tok);
    if (loopDepth_ == 0)
        err_.error("Parser", "'break' outside loop", tok.line, tok.column);
    consume(TokenType::SEMICOLON, "Expected ';' after 'break'");
    return stmt;
}

StmtPtr Parser::parseContinueStmt() {
    Token tok = advance();
    auto stmt = std::make_unique<Stmt>(StmtKind::CONTINUE_STMT, tok);
    if (loopDepth_ == 0)
        err_.error("Parser", "'continue' outside loop", tok.line, tok.column);
    consume(TokenType::SEMICOLON, "Expected ';' after 'continue'");
    return stmt;
}

StmtPtr Parser::parseInputStmt() {
    Token cinTok = advance();   // consume 'cin'
    auto stmt    = std::make_unique<Stmt>(StmtKind::INPUT_STMT, cinTok);

    consume(TokenType::RSHIFT, "Expected '>>' after 'cin'");

    if (!check(TokenType::IDENTIFIER)) {
        err_.error("Parser", "Expected variable name after 'cin >>'",
                   peek().line, peek().column);
        consumeUntil({TokenType::SEMICOLON});
    } else {
        stmt->inputVar = advance().lexeme;
    }
    consume(TokenType::SEMICOLON, "Expected ';' after cin statement");
    return stmt;
}

StmtPtr Parser::parseOutputStmt() {
    Token coutTok = advance();   // consume 'cout'
    auto stmt     = std::make_unique<Stmt>(StmtKind::OUTPUT_STMT, coutTok);

    consume(TokenType::LSHIFT, "Expected '<<' after 'cout'");
    stmt->outputExpr = parseExpr();

    // Support chained: cout << a << b  (each << becomes a separate output)
    // We handle this by wrapping in a block at semantic level.
    // For simplicity, only parse the first expression here.
    consume(TokenType::SEMICOLON, "Expected ';' after cout statement");
    return stmt;
}

StmtPtr Parser::parseExprStmt() {
    Token tok = peek();
    auto stmt = std::make_unique<Stmt>(StmtKind::EXPR_STMT, tok);
    stmt->expr = parseExpr();
    consume(TokenType::SEMICOLON, "Expected ';' after expression");
    return stmt;
}

// ===========================================================================
// Expression parsing (operator precedence via recursive descent)
// ===========================================================================
ExprPtr Parser::parseExpr() {
    return parseAssignment();
}

ExprPtr Parser::parseAssignment() {
    ExprPtr left = parseLogOr();

    if (match({TokenType::ASSIGN, TokenType::PLUS_ASSIGN,
               TokenType::MINUS_ASSIGN, TokenType::STAR_ASSIGN,
               TokenType::SLASH_ASSIGN})) {
        Token op = previous();
        ExprPtr right = parseAssignment();

        auto expr       = std::make_unique<Expr>(ExprKind::ASSIGN, op);
        expr->assignOp  = op.type;
        expr->left      = std::move(left);
        expr->right     = std::move(right);
        return expr;
    }
    return left;
}

ExprPtr Parser::parseLogOr() {
    ExprPtr left = parseLogAnd();
    while (match(TokenType::PIPE_PIPE)) {
        Token op    = previous();
        auto  expr  = std::make_unique<Expr>(ExprKind::BINARY_OP, op);
        expr->left  = std::move(left);
        expr->right = parseLogAnd();
        left        = std::move(expr);
    }
    return left;
}

ExprPtr Parser::parseLogAnd() {
    ExprPtr left = parseEquality();
    while (match(TokenType::AMP_AMP)) {
        Token op    = previous();
        auto  expr  = std::make_unique<Expr>(ExprKind::BINARY_OP, op);
        expr->left  = std::move(left);
        expr->right = parseEquality();
        left        = std::move(expr);
    }
    return left;
}

ExprPtr Parser::parseEquality() {
    ExprPtr left = parseRelational();
    while (match({TokenType::EQ_EQ, TokenType::BANG_EQ})) {
        Token op    = previous();
        auto  expr  = std::make_unique<Expr>(ExprKind::BINARY_OP, op);
        expr->left  = std::move(left);
        expr->right = parseRelational();
        left        = std::move(expr);
    }
    return left;
}

ExprPtr Parser::parseRelational() {
    ExprPtr left = parseAddition();
    while (match({TokenType::LESS, TokenType::LESS_EQ,
                  TokenType::GREATER, TokenType::GREATER_EQ})) {
        Token op    = previous();
        auto  expr  = std::make_unique<Expr>(ExprKind::BINARY_OP, op);
        expr->left  = std::move(left);
        expr->right = parseAddition();
        left        = std::move(expr);
    }
    return left;
}

ExprPtr Parser::parseAddition() {
    ExprPtr left = parseMultiply();
    while (match({TokenType::PLUS, TokenType::MINUS})) {
        Token op    = previous();
        auto  expr  = std::make_unique<Expr>(ExprKind::BINARY_OP, op);
        expr->left  = std::move(left);
        expr->right = parseMultiply();
        left        = std::move(expr);
    }
    return left;
}

ExprPtr Parser::parseMultiply() {
    ExprPtr left = parseUnary();
    while (match({TokenType::STAR, TokenType::SLASH, TokenType::PERCENT})) {
        Token op    = previous();
        auto  expr  = std::make_unique<Expr>(ExprKind::BINARY_OP, op);
        expr->left  = std::move(left);
        expr->right = parseUnary();
        left        = std::move(expr);
    }
    return left;
}

ExprPtr Parser::parseUnary() {
    if (match({TokenType::BANG, TokenType::MINUS})) {
        Token op    = previous();
        auto  expr  = std::make_unique<Expr>(ExprKind::UNARY_OP, op);
        expr->left  = parseUnary();
        return expr;
    }
    // Prefix ++ / --
    if (match({TokenType::PLUS_PLUS, TokenType::MINUS_MINUS})) {
        Token op   = previous();
        auto  expr = std::make_unique<Expr>(ExprKind::INC_DEC, op);
        expr->left = parseUnary();
        return expr;
    }
    return parsePostfix();
}

ExprPtr Parser::parsePostfix() {
    ExprPtr expr = parsePrimary();
    if (match({TokenType::PLUS_PLUS, TokenType::MINUS_MINUS})) {
        Token op      = previous();
        auto  postfix = std::make_unique<Expr>(ExprKind::INC_DEC, op);
        postfix->left = std::move(expr);
        postfix->name = "post";
        return postfix;
    }
    return expr;
}

ExprPtr Parser::parsePrimary() {
    // Integer literal
    if (match(TokenType::INT_LITERAL)) {
        auto expr    = std::make_unique<Expr>(ExprKind::INT_LIT, previous());
        expr->intVal = std::stoi(previous().lexeme);
        expr->evalType = DataType::INT;
        return expr;
    }
    // Float literal
    if (match(TokenType::FLOAT_LITERAL)) {
        auto expr      = std::make_unique<Expr>(ExprKind::FLOAT_LIT, previous());
        expr->floatVal = std::stof(previous().lexeme);
        expr->evalType = DataType::FLOAT;
        return expr;
    }
    // Bool literal
    if (match(TokenType::BOOL_LITERAL)) {
        auto expr      = std::make_unique<Expr>(ExprKind::BOOL_LIT, previous());
        expr->boolVal  = (previous().lexeme == "true");
        expr->evalType = DataType::BOOL;
        return expr;
    }
    // String literal
    if (match(TokenType::STRING_LITERAL)) {
        auto expr    = std::make_unique<Expr>(ExprKind::STRING_LIT, previous());
        expr->strVal = previous().value;
        return expr;
    }
    // Identifier or function call
    if (match(TokenType::IDENTIFIER)) {
        Token nameTok = previous();
        // Function call?
        if (match(TokenType::LPAREN)) {
            auto expr  = std::make_unique<Expr>(ExprKind::CALL, nameTok);
            expr->name = nameTok.lexeme;
            expr->args = parseArgList();
            consume(TokenType::RPAREN, "Expected ')' after function arguments");
            return expr;
        }
        // Plain identifier
        auto expr   = std::make_unique<Expr>(ExprKind::IDENTIFIER, nameTok);
        expr->name  = nameTok.lexeme;
        return expr;
    }
    // Grouped expression
    if (match(TokenType::LPAREN)) {
        ExprPtr inner = parseExpr();
        consume(TokenType::RPAREN, "Expected ')' after expression");
        return inner;
    }

    err_.error("Parser", "Expected expression, got '" + peek().lexeme + "'", peek().line, peek().column);
    std::cout << "\n\033[33m[ERROR RECOVERY] Phrase-level recovery\033[0m\n";
    std::cout << "Expected: operand, Found: '" << peek().lexeme << "'\n";

    // If we find an operator when expecting an operand, insert a dummy operand '0' and do NOT consume the operator
    if (peek().type == TokenType::STAR  || peek().type == TokenType::SLASH ||
        peek().type == TokenType::PLUS  || peek().type == TokenType::MINUS ||
        peek().type == TokenType::PERCENT) {
        std::cout << "\033[32m[RECOVERY] Inserting dummy operand '0'\033[0m\n";
        Token dummyTok(TokenType::INT_LITERAL, "0", peek().line, peek().column);
        auto dummy_expr = std::make_unique<Expr>(ExprKind::INT_LIT, dummyTok);
        dummy_expr->intVal = 0;
        dummy_expr->evalType = DataType::INT;
        return dummy_expr;
    }

    // Otherwise delete the unexpected token and return a dummy operand
    std::cout << "\033[32m[RECOVERY] Deleting unexpected '" << peek().lexeme << "'\033[0m\n";
    Token dummy = peek();
    advance();
    auto dummy_expr    = std::make_unique<Expr>(ExprKind::INT_LIT, dummy);
    dummy_expr->intVal = 0;
    dummy_expr->evalType = DataType::INT;
    return dummy_expr;
}

std::vector<ExprPtr> Parser::parseArgList() {
    std::vector<ExprPtr> args;
    if (check(TokenType::RPAREN)) return args;
    do {
        args.push_back(parseExpr());
    } while (match(TokenType::COMMA));
    return args;
}
