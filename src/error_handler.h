// =============================================================================
// error_handler.h — Centralised error reporting and recovery for the compiler
// =============================================================================
#pragma once
#include <string>
#include <vector>
#include <iostream>

// ---------------------------------------------------------------------------
// Error severity levels
// ---------------------------------------------------------------------------
enum class ErrorSeverity { WARNING, ERROR, FATAL };

// ---------------------------------------------------------------------------
// A single diagnostic entry
// ---------------------------------------------------------------------------
struct Diagnostic {
    ErrorSeverity severity;
    std::string   phase;    // "Lexer" | "Parser" | "Semantic" | "CodeGen"
    std::string   message;
    int           line;
    int           column;

    std::string toString() const;
};

// ---------------------------------------------------------------------------
// ErrorHandler — collects diagnostics; provides panic-mode recovery helpers
// ---------------------------------------------------------------------------
class ErrorHandler {
public:
    // Report a warning (does not increment error count)
    void warning(const std::string& phase,
                 const std::string& msg,
                 int line = 0, int col = 0);

    // Report a non-fatal error
    void error(const std::string& phase,
               const std::string& msg,
               int line = 0, int col = 0);

    // Report a fatal error (prints immediately and throws)
    [[noreturn]]
    void fatal(const std::string& phase,
               const std::string& msg,
               int line = 0, int col = 0);

    // Accessors
    bool        hasErrors()   const { return errorCount_ > 0; }
    int         errorCount()  const { return errorCount_; }
    int         warningCount()const { return warnCount_;  }

    // Print all collected diagnostics to stderr
    void printAll() const;

    // Clear all diagnostics (useful between compilation units)
    void clear();

private:
    std::vector<Diagnostic> diags_;
    int errorCount_ = 0;
    int warnCount_  = 0;

    void emit(ErrorSeverity sev,
              const std::string& phase,
              const std::string& msg,
              int line, int col);
};
