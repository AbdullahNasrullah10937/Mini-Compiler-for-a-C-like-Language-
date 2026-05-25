// =============================================================================
// symbol_table.h — Symbol table with nested scope support
// =============================================================================
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <optional>
#include <iostream>

// ---------------------------------------------------------------------------
// DataType — the set of types the language supports
// ---------------------------------------------------------------------------
enum class DataType {
    INT,
    FLOAT,
    BOOL,
    VOID,
    UNKNOWN   // used for type-error recovery
};

inline std::string dataTypeToString(DataType dt) {
    switch (dt) {
        case DataType::INT:     return "int";
        case DataType::FLOAT:   return "float";
        case DataType::BOOL:    return "bool";
        case DataType::VOID:    return "void";
        default:                return "unknown";
    }
}

// ---------------------------------------------------------------------------
// SymbolKind — distinguishes variables from functions
// ---------------------------------------------------------------------------
enum class SymbolKind { VARIABLE, FUNCTION, PARAMETER };

inline std::string symbolKindToString(SymbolKind k) {
    switch (k) {
        case SymbolKind::VARIABLE:  return "variable";
        case SymbolKind::FUNCTION:  return "function";
        case SymbolKind::PARAMETER: return "parameter";
        default:                    return "unknown";
    }
}

// ---------------------------------------------------------------------------
// SymbolInfo — one entry in the symbol table
// ---------------------------------------------------------------------------
struct SymbolInfo {
    std::string             name;
    DataType                type;
    SymbolKind              kind;
    int                     scopeLevel;
    int                     line;           // declaration line
    bool                    isInitialized;
    bool                    isUsed;

    // For functions: return type and parameter types
    DataType                returnType;
    std::vector<DataType>   paramTypes;
    std::vector<std::string>paramNames;

    SymbolInfo()
        : type(DataType::UNKNOWN), kind(SymbolKind::VARIABLE),
          scopeLevel(0), line(0), isInitialized(false), isUsed(false),
          returnType(DataType::VOID) {}
};

// ---------------------------------------------------------------------------
// Scope — a single scope level (hash map of name → SymbolInfo)
// ---------------------------------------------------------------------------
struct Scope {
    int                                        level;
    std::string                                name;  // e.g. "global", "main", "if-block"
    std::unordered_map<std::string, SymbolInfo> symbols;

    Scope(int lvl, std::string nm) : level(lvl), name(std::move(nm)) {}
};

// ---------------------------------------------------------------------------
// SymbolTable — manages a stack of scopes
// ---------------------------------------------------------------------------
class SymbolTable {
public:
    SymbolTable();

    // Scope management
    void enterScope(const std::string& name = "");
    void exitScope();
    int  currentScopeLevel() const { return static_cast<int>(scopes_.size()) - 1; }

    // Symbol insertion
    // Returns false (and does NOT insert) if name already declared in current scope
    bool insert(const SymbolInfo& info);

    // Symbol lookup — searches from inner-most scope outward
    std::optional<SymbolInfo*> lookup(const std::string& name);

    // Lookup only in the current (innermost) scope
    std::optional<SymbolInfo*> lookupCurrent(const std::string& name);

    // Mark a symbol as used (for "declared but never used" warnings)
    bool markUsed(const std::string& name);

    // Mark a symbol as initialized
    bool markInitialized(const std::string& name);

    // Print the entire symbol table (for debugging / report)
    void print() const;

    // Return all symbols in all scopes (for report generation)
    std::vector<SymbolInfo> getAllSymbols() const;

private:
    std::vector<Scope> scopes_;
    int                nextScope_ = 0;
};
