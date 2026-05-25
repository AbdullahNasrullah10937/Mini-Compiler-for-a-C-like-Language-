// =============================================================================
// token.h — Token type definitions for the Mini-Compiler
// =============================================================================
#pragma once
#include <string>

// ---------------------------------------------------------------------------
// All token types recognised by the scanner
// ---------------------------------------------------------------------------
enum class TokenType {
    // --- Literals ---
    INT_LITERAL,
    FLOAT_LITERAL,
    BOOL_LITERAL,    // true / false
    STRING_LITERAL,

    // --- Identifiers ---
    IDENTIFIER,

    // --- Keywords ---
    KW_INT,
    KW_FLOAT,
    KW_BOOL,
    KW_VOID,
    KW_IF,
    KW_ELSE,
    KW_WHILE,
    KW_FOR,
    KW_RETURN,
    KW_CIN,
    KW_COUT,
    KW_TRUE,
    KW_FALSE,
    KW_BREAK,
    KW_CONTINUE,

    // --- Arithmetic Operators ---
    PLUS,           // +
    MINUS,          // -
    STAR,           // *
    SLASH,          // /
    PERCENT,        // %

    // --- Relational Operators ---
    EQ_EQ,          // ==
    BANG_EQ,        // !=
    LESS,           // <
    LESS_EQ,        // <=
    GREATER,        // >
    GREATER_EQ,     // >=

    // --- Logical Operators ---
    AMP_AMP,        // &&
    PIPE_PIPE,      // ||
    BANG,           // !

    // --- Assignment ---
    ASSIGN,         // =
    PLUS_ASSIGN,    // +=
    MINUS_ASSIGN,   // -=
    STAR_ASSIGN,    // *=
    SLASH_ASSIGN,   // /=

    // --- Increment / Decrement ---
    PLUS_PLUS,      // ++
    MINUS_MINUS,    // --

    // --- Stream operators ---
    LSHIFT,         // <<
    RSHIFT,         // >>

    // --- Punctuation ---
    SEMICOLON,      // ;
    COLON,          // :
    COMMA,          // ,
    DOT,            // .

    // --- Delimiters ---
    LPAREN,         // (
    RPAREN,         // )
    LBRACE,         // {
    RBRACE,         // }
    LBRACKET,       // [
    RBRACKET,       // ]

    // --- Special ---
    END_OF_FILE,
    UNKNOWN
};

// ---------------------------------------------------------------------------
// Human-readable names for each token type (useful for error messages)
// ---------------------------------------------------------------------------
inline std::string tokenTypeToString(TokenType t) {
    switch (t) {
        case TokenType::INT_LITERAL:    return "INT_LITERAL";
        case TokenType::FLOAT_LITERAL:  return "FLOAT_LITERAL";
        case TokenType::BOOL_LITERAL:   return "BOOL_LITERAL";
        case TokenType::STRING_LITERAL: return "STRING_LITERAL";
        case TokenType::IDENTIFIER:     return "IDENTIFIER";
        case TokenType::KW_INT:         return "int";
        case TokenType::KW_FLOAT:       return "float";
        case TokenType::KW_BOOL:        return "bool";
        case TokenType::KW_VOID:        return "void";
        case TokenType::KW_IF:          return "if";
        case TokenType::KW_ELSE:        return "else";
        case TokenType::KW_WHILE:       return "while";
        case TokenType::KW_FOR:         return "for";
        case TokenType::KW_RETURN:      return "return";
        case TokenType::KW_CIN:         return "cin";
        case TokenType::KW_COUT:        return "cout";
        case TokenType::KW_TRUE:        return "true";
        case TokenType::KW_FALSE:       return "false";
        case TokenType::KW_BREAK:       return "break";
        case TokenType::KW_CONTINUE:    return "continue";
        case TokenType::PLUS:           return "+";
        case TokenType::MINUS:          return "-";
        case TokenType::STAR:           return "*";
        case TokenType::SLASH:          return "/";
        case TokenType::PERCENT:        return "%";
        case TokenType::EQ_EQ:          return "==";
        case TokenType::BANG_EQ:        return "!=";
        case TokenType::LESS:           return "<";
        case TokenType::LESS_EQ:        return "<=";
        case TokenType::GREATER:        return ">";
        case TokenType::GREATER_EQ:     return ">=";
        case TokenType::AMP_AMP:        return "&&";
        case TokenType::PIPE_PIPE:      return "||";
        case TokenType::BANG:           return "!";
        case TokenType::ASSIGN:         return "=";
        case TokenType::PLUS_ASSIGN:    return "+=";
        case TokenType::MINUS_ASSIGN:   return "-=";
        case TokenType::STAR_ASSIGN:    return "*=";
        case TokenType::SLASH_ASSIGN:   return "/=";
        case TokenType::PLUS_PLUS:      return "++";
        case TokenType::MINUS_MINUS:    return "--";
        case TokenType::LSHIFT:         return "<<";
        case TokenType::RSHIFT:         return ">>";
        case TokenType::SEMICOLON:      return ";";
        case TokenType::COLON:          return ":";
        case TokenType::COMMA:          return ",";
        case TokenType::DOT:            return ".";
        case TokenType::LPAREN:         return "(";
        case TokenType::RPAREN:         return ")";
        case TokenType::LBRACE:         return "{";
        case TokenType::RBRACE:         return "}";
        case TokenType::LBRACKET:       return "[";
        case TokenType::RBRACKET:       return "]";
        case TokenType::END_OF_FILE:    return "EOF";
        default:                        return "UNKNOWN";
    }
}

// ---------------------------------------------------------------------------
// Token — a single lexical unit
// ---------------------------------------------------------------------------
struct Token {
    TokenType   type;
    std::string lexeme;   // raw text from source
    std::string value;    // processed value (e.g. numeric string)
    int         line;
    int         column;

    Token(TokenType type = TokenType::UNKNOWN,
          std::string lexeme = "",
          int line = 0,
          int col = 0)
        : type(type), lexeme(std::move(lexeme)), value(this->lexeme),
          line(line), column(col) {}

    bool is(TokenType t) const { return type == t; }

    std::string toString() const {
        return "[" + tokenTypeToString(type) + " | \"" + lexeme
               + "\" | L" + std::to_string(line)
               + ":C" + std::to_string(column) + "]";
    }
};
