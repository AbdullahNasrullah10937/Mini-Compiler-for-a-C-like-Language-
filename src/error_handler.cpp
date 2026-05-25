// =============================================================================
// error_handler.cpp — Implementation of ErrorHandler
// =============================================================================
#include "error_handler.h"
#include <stdexcept>
#include <sstream>
#include <iomanip>

// ---------------------------------------------------------------------------
// Diagnostic::toString
// ---------------------------------------------------------------------------
std::string Diagnostic::toString() const {
    std::ostringstream oss;

    // Severity tag
    switch (severity) {
        case ErrorSeverity::WARNING: oss << "\033[33m[WARNING]\033[0m"; break;
        case ErrorSeverity::ERROR:   oss << "\033[31m[ERROR]  \033[0m"; break;
        case ErrorSeverity::FATAL:   oss << "\033[35m[FATAL]  \033[0m"; break;
    }

    oss << " [" << phase << "]";

    if (line > 0) {
        oss << " (line " << line;
        if (column > 0) oss << ", col " << column;
        oss << ")";
    }

    oss << " : " << message;
    return oss.str();
}

// ---------------------------------------------------------------------------
// Private helper — adds a diagnostic and maintains counters
// ---------------------------------------------------------------------------
void ErrorHandler::emit(ErrorSeverity sev,
                         const std::string& phase,
                         const std::string& msg,
                         int line, int col) {
    diags_.push_back({sev, phase, msg, line, col});
    if (sev == ErrorSeverity::WARNING)
        ++warnCount_;
    else
        ++errorCount_;

    // Print immediately so the user sees errors as they accumulate
    std::cerr << diags_.back().toString() << "\n";
}

// ---------------------------------------------------------------------------
// Public interface
// ---------------------------------------------------------------------------
void ErrorHandler::warning(const std::string& phase,
                            const std::string& msg,
                            int line, int col) {
    emit(ErrorSeverity::WARNING, phase, msg, line, col);
}

void ErrorHandler::error(const std::string& phase,
                          const std::string& msg,
                          int line, int col) {
    emit(ErrorSeverity::ERROR, phase, msg, line, col);
}

void ErrorHandler::fatal(const std::string& phase,
                          const std::string& msg,
                          int line, int col) {
    emit(ErrorSeverity::FATAL, phase, msg, line, col);
    throw std::runtime_error("[FATAL] " + phase + ": " + msg);
}

void ErrorHandler::printAll() const {
    // Print all diagnostics first (already printed immediately via emit())
    // Just show the summary box
    const char* RESET  = "\033[0m";
    const char* BOLD   = "\033[1m";
    const char* RED    = "\033[31m";
    const char* YELLOW = "\033[33m";
    const char* GREEN  = "\033[32m";
    const char* CYAN   = "\033[96m";
    const char* WHITE  = "\033[97m";

    std::cout << "\n" << BOLD << CYAN
              << "  ┌───────────────────────────────────────────\n"
              << "  │        Compilation Summary               │\n"
              << "  ├───────────────────────────────────────────\n"
              << RESET;

    // Errors line
    std::cout << CYAN << BOLD << "  │  " << RESET << WHITE << "Errors   : ";
    if (errorCount_ > 0)
        std::cout << RED << BOLD << errorCount_ << RESET;
    else
        std::cout << GREEN << BOLD << errorCount_ << RESET;
    std::cout << "\n";

    // Warnings line
    std::cout << CYAN << BOLD << "  │  " << RESET << WHITE << "Warnings : ";
    if (warnCount_ > 0)
        std::cout << YELLOW << BOLD << warnCount_ << RESET;
    else
        std::cout << GREEN << BOLD << warnCount_ << RESET;
    std::cout << "\n";

    std::cout << CYAN << BOLD
              << "  └───────────────────────────────────────────\n"
              << RESET << "\n";
}

void ErrorHandler::clear() {
    diags_.clear();
    errorCount_ = 0;
    warnCount_  = 0;
}
