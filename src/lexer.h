// =============================================================================
// lexer.h — Lexical analyser (scanner) interface
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "token.h"
#include "error_handler.h"

// ---------------------------------------------------------------------------
// Lexer — converts source text into a flat list of Tokens
// ---------------------------------------------------------------------------
class Lexer {
public:
    Lexer(std::string source, ErrorHandler& err);

    // Tokenise the entire source and return all tokens
    // (the last token is always END_OF_FILE)
    std::vector<Token> tokenize();

    // Print all tokens (for debugging / report)
    static void printTokens(const std::vector<Token>& tokens);

private:
    // ---- scanning helpers ----
    char    peek()      const;
    char    peekNext()  const;
    char    advance();
    bool    isAtEnd()   const;
    bool    match(char expected);

    // ---- token builders ----
    Token   makeToken(TokenType t) const;
    Token   makeToken(TokenType t, const std::string& lex) const;
    void    skipWhitespaceAndComments();

    // ---- specific scanners ----
    Token   scanNumber();
    Token   scanString();
    Token   scanIdentifierOrKeyword();

    // ---- source state ----
    std::string source_;
    size_t      start_  = 0;   // start of current lexeme
    size_t      current_= 0;   // current character position
    int         line_   = 1;
    int         col_    = 1;
    int         startCol_ = 1;

    ErrorHandler& err_;

    // ---- keyword table ----
    static const std::unordered_map<std::string, TokenType> keywords_;
};
