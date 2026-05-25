// =============================================================================
// lexer.cpp — Lexical analyser implementation
// =============================================================================
#include "lexer.h"
#include <cctype>
#include <sstream>
#include <iomanip>
#include <iostream>

// ---------------------------------------------------------------------------
// Keyword table
// ---------------------------------------------------------------------------
const std::unordered_map<std::string, TokenType> Lexer::keywords_ = {
    {"int",      TokenType::KW_INT},
    {"float",    TokenType::KW_FLOAT},
    {"bool",     TokenType::KW_BOOL},
    {"void",     TokenType::KW_VOID},
    {"if",       TokenType::KW_IF},
    {"else",     TokenType::KW_ELSE},
    {"while",    TokenType::KW_WHILE},
    {"for",      TokenType::KW_FOR},
    {"return",   TokenType::KW_RETURN},
    {"cin",      TokenType::KW_CIN},
    {"cout",     TokenType::KW_COUT},
    {"true",     TokenType::KW_TRUE},
    {"false",    TokenType::KW_FALSE},
    {"break",    TokenType::KW_BREAK},
    {"continue", TokenType::KW_CONTINUE},
};

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
Lexer::Lexer(std::string source, ErrorHandler& err)
    : source_(std::move(source)), err_(err) {}

// ---------------------------------------------------------------------------
// Low-level helpers
// ---------------------------------------------------------------------------
char Lexer::peek() const {
    if (isAtEnd()) return '\0';
    return source_[current_];
}

char Lexer::peekNext() const {
    if (current_ + 1 >= source_.size()) return '\0';
    return source_[current_ + 1];
}

char Lexer::advance() {
    char c = source_[current_++];
    if (c == '\n') { ++line_; col_ = 1; }
    else           { ++col_; }
    return c;
}

bool Lexer::isAtEnd() const { return current_ >= source_.size(); }

bool Lexer::match(char expected) {
    if (isAtEnd() || source_[current_] != expected) return false;
    advance();
    return true;
}

Token Lexer::makeToken(TokenType t) const {
    std::string lex = source_.substr(start_, current_ - start_);
    return Token(t, lex, line_, startCol_);
}

Token Lexer::makeToken(TokenType t, const std::string& lex) const {
    return Token(t, lex, line_, startCol_);
}

// ---------------------------------------------------------------------------
// Skip whitespace and both comment styles
// ---------------------------------------------------------------------------
void Lexer::skipWhitespaceAndComments() {
    while (!isAtEnd()) {
        char c = peek();
        switch (c) {
            case ' ': case '\r': case '\t': case '\n':
                advance();
                break;
            case '/':
                if (peekNext() == '/') {
                    // Single-line comment — consume until end of line
                    while (!isAtEnd() && peek() != '\n') advance();
                }
                else if (peekNext() == '*') {
                    // Multi-line comment
                    advance(); advance();   // consume '/*'
                    int startLine = line_;
                    while (!isAtEnd()) {
                        if (peek() == '*' && peekNext() == '/') {
                            advance(); advance();   // consume '*/'
                            goto next_iter;
                        }
                        advance();
                    }
                    err_.error("Lexer",
                        "Unterminated block comment starting at line "
                        + std::to_string(startLine));
                }
                else return;
                break;
            default:
                return;
        }
        next_iter:;
    }
}

// ---------------------------------------------------------------------------
// Scan a numeric literal (integer or float)
// ---------------------------------------------------------------------------
Token Lexer::scanNumber() {
    while (std::isdigit(peek())) advance();

    bool isFloat = false;
    if (peek() == '.' && std::isdigit(peekNext())) {
        isFloat = true;
        advance();   // consume '.'
        while (std::isdigit(peek())) advance();
    }

    // Optional scientific notation: e/E [+-]? digits
    if ((peek() == 'e' || peek() == 'E')) {
        char nx = peekNext();
        if (std::isdigit(nx) || nx == '+' || nx == '-') {
            isFloat = true;
            advance();
            if (peek() == '+' || peek() == '-') advance();
            if (!std::isdigit(peek())) {
                err_.error("Lexer", "Invalid scientific notation", line_, startCol_);
            }
            while (std::isdigit(peek())) advance();
        }
    }

    return makeToken(isFloat ? TokenType::FLOAT_LITERAL : TokenType::INT_LITERAL);
}

// ---------------------------------------------------------------------------
// Scan a string literal "..."
// ---------------------------------------------------------------------------
Token Lexer::scanString() {
    std::string value;
    while (!isAtEnd() && peek() != '"') {
        if (peek() == '\\') {
            advance();
            switch (peek()) {
                case 'n':  value += '\n'; advance(); break;
                case 't':  value += '\t'; advance(); break;
                case '\\': value += '\\'; advance(); break;
                case '"':  value += '"';  advance(); break;
                default:
                    err_.warning("Lexer",
                        std::string("Unknown escape sequence: \\") + peek(),
                        line_, col_);
                    value += peek(); advance();
            }
        } else {
            value += advance();
        }
    }
    if (isAtEnd()) {
        err_.error("Lexer", "Unterminated string literal", line_, startCol_);
        return makeToken(TokenType::UNKNOWN);
    }
    advance();   // closing "
    Token tok = makeToken(TokenType::STRING_LITERAL);
    tok.value  = value;
    return tok;
}

// ---------------------------------------------------------------------------
// Scan an identifier or keyword
// ---------------------------------------------------------------------------
Token Lexer::scanIdentifierOrKeyword() {
    while (std::isalnum(peek()) || peek() == '_') advance();
    std::string text = source_.substr(start_, current_ - start_);
    auto it = keywords_.find(text);
    if (it != keywords_.end()) {
        TokenType kw = it->second;
        // true/false → BOOL_LITERAL for convenience
        if (kw == TokenType::KW_TRUE || kw == TokenType::KW_FALSE)
            return makeToken(TokenType::BOOL_LITERAL, text);
        return makeToken(kw, text);
    }
    return makeToken(TokenType::IDENTIFIER, text);
}

// ---------------------------------------------------------------------------
// Main tokenization loop
// ---------------------------------------------------------------------------
std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;

    while (true) {
        skipWhitespaceAndComments();
        if (isAtEnd()) break;

        start_    = current_;
        startCol_ = col_;
        char c    = advance();

        Token tok(TokenType::UNKNOWN, "", line_, startCol_);

        switch (c) {
            // --- Single-character tokens ---
            case '(': tok = makeToken(TokenType::LPAREN);    break;
            case ')': tok = makeToken(TokenType::RPAREN);    break;
            case '{': tok = makeToken(TokenType::LBRACE);    break;
            case '}': tok = makeToken(TokenType::RBRACE);    break;
            case '[': tok = makeToken(TokenType::LBRACKET);  break;
            case ']': tok = makeToken(TokenType::RBRACKET);  break;
            case ';': tok = makeToken(TokenType::SEMICOLON); break;
            case ',': tok = makeToken(TokenType::COMMA);     break;
            case '.': tok = makeToken(TokenType::DOT);       break;
            case ':': tok = makeToken(TokenType::COLON);     break;
            case '%': tok = makeToken(TokenType::PERCENT);   break;

            // --- One or two character tokens ---
            case '+':
                if      (match('+')) tok = makeToken(TokenType::PLUS_PLUS);
                else if (match('=')) tok = makeToken(TokenType::PLUS_ASSIGN);
                else                 tok = makeToken(TokenType::PLUS);
                break;
            case '-':
                if      (match('-')) tok = makeToken(TokenType::MINUS_MINUS);
                else if (match('=')) tok = makeToken(TokenType::MINUS_ASSIGN);
                else                 tok = makeToken(TokenType::MINUS);
                break;
            case '*':
                tok = match('=') ? makeToken(TokenType::STAR_ASSIGN)
                                 : makeToken(TokenType::STAR);
                break;
            case '/':
                tok = match('=') ? makeToken(TokenType::SLASH_ASSIGN)
                                 : makeToken(TokenType::SLASH);
                break;
            case '!':
                tok = match('=') ? makeToken(TokenType::BANG_EQ)
                                 : makeToken(TokenType::BANG);
                break;
            case '=':
                tok = match('=') ? makeToken(TokenType::EQ_EQ)
                                 : makeToken(TokenType::ASSIGN);
                break;
            case '<':
                if      (match('=')) tok = makeToken(TokenType::LESS_EQ);
                else if (match('<')) tok = makeToken(TokenType::LSHIFT);
                else                 tok = makeToken(TokenType::LESS);
                break;
            case '>':
                if      (match('=')) tok = makeToken(TokenType::GREATER_EQ);
                else if (match('>')) tok = makeToken(TokenType::RSHIFT);
                else                 tok = makeToken(TokenType::GREATER);
                break;
            case '&':
                if (match('&')) tok = makeToken(TokenType::AMP_AMP);
                else {
                    err_.error("Lexer", "Expected '&&', single '&' not supported",
                               line_, startCol_);
                    tok = makeToken(TokenType::UNKNOWN);
                }
                break;
            case '|':
                if (match('|')) tok = makeToken(TokenType::PIPE_PIPE);
                else {
                    err_.error("Lexer", "Expected '||', single '|' not supported",
                               line_, startCol_);
                    tok = makeToken(TokenType::UNKNOWN);
                }
                break;

            // --- Literals ---
            case '"': tok = scanString(); break;

            default:
                if (std::isdigit(c)) {
                    --current_; --col_;   // back up so scanNumber sees the first digit
                    start_ = current_;
                    startCol_ = col_;
                    advance();
                    tok = scanNumber();
                } else if (std::isalpha(c) || c == '_') {
                    --current_; --col_;
                    start_ = current_;
                    startCol_ = col_;
                    advance();
                    tok = scanIdentifierOrKeyword();
                } else {
                    err_.error("Lexer",
                        std::string("Unexpected character '") + c + "'",
                        line_, startCol_);
                    tok = makeToken(TokenType::UNKNOWN);
                }
                break;
        }
        tokens.push_back(tok);
    }

    tokens.emplace_back(TokenType::END_OF_FILE, "", line_, col_);
    return tokens;
}

// ---------------------------------------------------------------------------
// printTokens — for debug / report
// ---------------------------------------------------------------------------
void Lexer::printTokens(const std::vector<Token>& tokens) {
    std::cout << "\n";
    std::cout << "=============================================================================\n";
    std::cout << "                         TOKEN STREAM\n";
    std::cout << "=============================================================================\n";
    std::cout << std::left
              << std::setw(6)  << "Line"
              << std::setw(6)  << "Col"
              << std::setw(22) << "Type"
              << std::setw(30) << "Lexeme"
              << "\n";
    std::cout << "-----------------------------------------------------------------------------\n";
    for (const auto& tok : tokens) {
        std::cout << std::left
                  << std::setw(6)  << tok.line
                  << std::setw(6)  << tok.column
                  << std::setw(22) << tokenTypeToString(tok.type)
                  << std::setw(30) << ("\"" + tok.lexeme + "\"")
                  << "\n";
    }
    std::cout << "=============================================================================\n\n";
}
