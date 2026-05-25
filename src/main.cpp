// =============================================================================
// main.cpp — Mini-Compiler driver
// Phases: Lexer → Parser → Semantic Analyser → Code Generator
// =============================================================================
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <stdexcept>

// Enable ANSI colour codes on Windows 10+
#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  define NOMINMAX
// Rename TokenType to avoid collision with winnt.h's TokenType enum value
#  define TokenType WindowsTokenType
#  include <windows.h>
#  undef TokenType
// windows.h pollutes the global namespace with macros like ERROR and VOID.
// Undef them immediately before any of our headers see them.
#  undef ERROR
#  undef VOID
#  undef IGNORE
#  undef min
#  undef max
#endif

#include "error_handler.h"
#include "symbol_table.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "codegen.h"

// ---------------------------------------------------------------------------
// ANSI colour helpers
// ---------------------------------------------------------------------------
#define COL_RESET   "\033[0m"
#define COL_BOLD    "\033[1m"
#define COL_RED     "\033[31m"
#define COL_GREEN   "\033[32m"
#define COL_YELLOW  "\033[33m"
#define COL_BLUE    "\033[34m"
#define COL_MAGENTA "\033[35m"
#define COL_CYAN    "\033[36m"
#define COL_WHITE   "\033[37m"
#define COL_BRIGHT_GREEN   "\033[92m"
#define COL_BRIGHT_YELLOW  "\033[93m"
#define COL_BRIGHT_CYAN    "\033[96m"
#define COL_BRIGHT_WHITE   "\033[97m"
#define COL_BG_BLUE  "\033[44m"
#define COL_BG_GREEN "\033[42m"
#define COL_BG_RED   "\033[41m"

// ---------------------------------------------------------------------------
// Enable Windows virtual terminal processing for ANSI colours
// ---------------------------------------------------------------------------
static void enableAnsiColors() {
#ifdef _WIN32
    // Force UTF-8 output so box-drawing characters display correctly
    SetConsoleOutputCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        GetConsoleMode(hOut, &mode);
        SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
    HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
    if (hErr != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        GetConsoleMode(hErr, &mode);
        SetConsoleMode(hErr, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

// ---------------------------------------------------------------------------
// Read entire file into string
// ---------------------------------------------------------------------------
static std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << COL_RED << "[FATAL]" << COL_RESET
                  << " Cannot open source file: " << path << "\n";
        std::exit(1);
    }
    std::ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

// ---------------------------------------------------------------------------
// Print usage
// ---------------------------------------------------------------------------
static void printUsage(const char* prog) {
    std::cout << COL_BOLD << "Mini C-like Compiler\n" << COL_RESET;
    std::cout << "Usage: " << prog << " <source_file> [options]\n\n";
    std::cout << "Options:\n";
    std::cout << "  --tokens      Print token stream after lexing\n";
    std::cout << "  --symtable    Print symbol table after semantic analysis\n";
    std::cout << "  --tac         Print Three-Address Code (default: on)\n";
    std::cout << "  --no-tac      Suppress TAC output\n";
    std::cout << "  --all         Enable all output (tokens + symtable + tac)\n";
    std::cout << "  --help        Show this help message\n\n";
}

// ---------------------------------------------------------------------------
// Print compiler banner
// ---------------------------------------------------------------------------
static void printBanner() {
    std::cout << "\n";
    std::cout << COL_BOLD COL_BRIGHT_CYAN
              << "╔═══════════════════════════════════════════════════════════════════╗\n"
              << "║          Mini C-like Compiler  ─  All Phases Integrated           ║\n"
              << "║   Phases: Lexer │ Parser │ Semantic Analyser │ TAC Code Gen       ║\n"
              << "╚═══════════════════════════════════════════════════════════════════╝\n"
              << COL_RESET << "\n";
}

// ---------------------------------------------------------------------------
// Print a phase result line
// ---------------------------------------------------------------------------
static void printPhase(int num, const std::string& name, bool ok) {
    std::cout << COL_BOLD << "  [ Phase " << num << " ] "
              << COL_BRIGHT_WHITE << std::left;

    // Pad name
    std::string padded = name;
    while (padded.size() < 24) padded += ' ';
    std::cout << padded << COL_RESET;

    if (ok) {
        std::cout << COL_BRIGHT_GREEN << "✔  OK" << COL_RESET << "\n";
    } else {
        std::cout << COL_RED << "✘  FAILED" << COL_RESET << "\n";
    }
}

// ---------------------------------------------------------------------------
// Print section divider
// ---------------------------------------------------------------------------
static void printDivider(const std::string& label = "") {
    std::cout << COL_CYAN
              << "  ───────────────────────────────────────────────────────────────────\n"
              << COL_RESET;
    if (!label.empty()) {
        std::cout << COL_BOLD COL_BRIGHT_YELLOW << "  " << label << "\n" << COL_RESET;
    }
}

// ===========================================================================
// main
// ===========================================================================
int main(int argc, char* argv[]) {
    enableAnsiColors();

    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    // ---- Parse command-line flags ----
    std::string sourceFile;
    bool showTokens   = false;
    bool showSymTable = false;
    bool showTAC      = true;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if      (arg == "--tokens")   showTokens   = true;
        else if (arg == "--symtable") showSymTable = true;
        else if (arg == "--tac")      showTAC      = true;
        else if (arg == "--no-tac")   showTAC      = false;
        else if (arg == "--all") {
            showTokens = showSymTable = showTAC = true;
        }
        else if (arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        else if (arg[0] != '-') {
            sourceFile = arg;
        }
        else {
            std::cerr << COL_RED << "Unknown option: " << arg << COL_RESET << "\n";
            printUsage(argv[0]);
            return 1;
        }
    }

    if (sourceFile.empty()) {
        std::cerr << COL_RED << "[ERROR]" << COL_RESET << " No source file specified.\n";
        printUsage(argv[0]);
        return 1;
    }

    printBanner();

    std::cout << COL_BOLD << "  Source File : " << COL_BRIGHT_YELLOW
              << sourceFile << COL_RESET << "\n\n";

    printDivider("Compilation Phases");
    std::cout << "\n";

    // ---- Read source ----
    std::string source = readFile(sourceFile);

    // ---- Shared infrastructure ----
    ErrorHandler errHandler;
    SymbolTable  symTable;

    int exitCode = 0;
    int errorsAfterLex = 0;

    try {
        // ================================================================
        // PHASE 1: Lexical Analysis
        // ================================================================
        Lexer lexer(source, errHandler);
        std::vector<Token> tokens = lexer.tokenize();
        errorsAfterLex = errHandler.errorCount();
        printPhase(1, "Lexical Analysis", errorsAfterLex == 0);

        if (showTokens) {
            std::cout << "\n";
            printDivider("Token Stream");
            Lexer::printTokens(tokens);
        }

        // Lexer errors are fatal — tokens may be malformed
        if (errorsAfterLex > 0) {
            std::cout << "\n";
            errHandler.printAll();
            return 1;
        }

        // ================================================================
        // PHASE 2: Syntax Analysis (Parsing)
        // ================================================================
        Parser parser(std::move(tokens), errHandler);
        std::vector<StmtPtr> ast = parser.parse();
        int errorsAfterParse = errHandler.errorCount();
        printPhase(2, "Syntax Analysis", errorsAfterParse == 0);

        // ================================================================
        // PHASE 3: Semantic Analysis
        // ================================================================
        SemanticAnalyser semantic(symTable, errHandler);
        semantic.analyse(ast);
        int errorsAfterSemantic = errHandler.errorCount();
        printPhase(3, "Semantic Analysis", errorsAfterSemantic == errorsAfterParse);

        if (showSymTable) {
            std::cout << "\n";
            printDivider("Symbol Table");
            symTable.print();
        }

        // ================================================================
        // PHASE 4: Intermediate Code Generation (TAC)
        // ================================================================
        if (errHandler.hasErrors()) {
            std::cout << "  " << COL_BOLD << "[ Phase 4 ] "
                      << COL_BRIGHT_WHITE << "Code Generation            "
                      << COL_YELLOW << "⊘  SKIPPED"
                      << COL_RESET << " (errors in prior phases)\n";
        } else {
            CodeGen codegen(symTable, errHandler);
            codegen.generate(ast);
            printPhase(4, "Code Generation", !errHandler.hasErrors());

            if (showTAC) {
                codegen.print();
            }
        }

        // ================================================================
        // Final Summary
        // ================================================================
        std::cout << "\n";
        printDivider();

        if (!errHandler.hasErrors()) {
            std::cout << "\n"
                      << COL_BG_GREEN COL_BOLD COL_WHITE
                      << "  ✔  COMPILATION SUCCESSFUL  "
                      << COL_RESET << "\n\n";

            if (!showSymTable)
                std::cout << COL_CYAN << "  Tip: Use --symtable to display the symbol table.\n" << COL_RESET;
            if (!showTAC)
                std::cout << COL_CYAN << "  Tip: Use --tac to display Three-Address Code.\n" << COL_RESET;
        } else {
            std::cout << "\n"
                      << COL_BG_RED COL_BOLD COL_WHITE
                      << "  ✘  COMPILATION FAILED  "
                      << COL_RESET << "\n\n";
            exitCode = 1;
        }

        errHandler.printAll();

    } catch (const std::runtime_error& e) {
        std::cerr << "\n" << COL_RED << "[FATAL] " << COL_RESET << e.what() << "\n";
        errHandler.printAll();
        exitCode = 1;
    } catch (const std::exception& e) {
        std::cerr << "\n" << COL_RED << "[EXCEPTION] " << COL_RESET << e.what() << "\n";
        exitCode = 1;
    }

    return exitCode;
}
