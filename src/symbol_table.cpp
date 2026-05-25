// =============================================================================
// symbol_table.cpp — Implementation of SymbolTable
// =============================================================================
#include "symbol_table.h"
#include <iomanip>
#include <sstream>

// ---------------------------------------------------------------------------
// Constructor — push the global scope immediately
// ---------------------------------------------------------------------------
SymbolTable::SymbolTable() {
    enterScope("global");
}

// ---------------------------------------------------------------------------
// Scope management
// ---------------------------------------------------------------------------
void SymbolTable::enterScope(const std::string& name) {
    std::string nm = name.empty()
        ? ("scope_" + std::to_string(nextScope_))
        : name;
    scopes_.emplace_back(static_cast<int>(scopes_.size()), nm);
    ++nextScope_;
}

void SymbolTable::exitScope() {
    if (scopes_.size() > 1)   // never pop global scope
        scopes_.pop_back();
}

// ---------------------------------------------------------------------------
// insert — add symbol to the innermost scope
// ---------------------------------------------------------------------------
bool SymbolTable::insert(const SymbolInfo& info) {
    auto& current = scopes_.back().symbols;
    if (current.count(info.name)) return false;  // already declared here
    current[info.name] = info;
    current[info.name].scopeLevel = currentScopeLevel();
    return true;
}

// ---------------------------------------------------------------------------
// lookup — walk scopes from innermost to outermost
// ---------------------------------------------------------------------------
std::optional<SymbolInfo*> SymbolTable::lookup(const std::string& name) {
    for (int i = static_cast<int>(scopes_.size()) - 1; i >= 0; --i) {
        auto it = scopes_[i].symbols.find(name);
        if (it != scopes_[i].symbols.end())
            return &it->second;
    }
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// lookupCurrent — only in the innermost scope
// ---------------------------------------------------------------------------
std::optional<SymbolInfo*> SymbolTable::lookupCurrent(const std::string& name) {
    auto it = scopes_.back().symbols.find(name);
    if (it != scopes_.back().symbols.end())
        return &it->second;
    return std::nullopt;
}

// ---------------------------------------------------------------------------
// markUsed / markInitialized
// ---------------------------------------------------------------------------
bool SymbolTable::markUsed(const std::string& name) {
    auto sym = lookup(name);
    if (sym) { (*sym)->isUsed = true; return true; }
    return false;
}

bool SymbolTable::markInitialized(const std::string& name) {
    auto sym = lookup(name);
    if (sym) { (*sym)->isInitialized = true; return true; }
    return false;
}

// ---------------------------------------------------------------------------
// print — pretty-print the symbol table
// ---------------------------------------------------------------------------
void SymbolTable::print() const {
    std::cout << "\n";
    std::cout << "=============================================================================\n";
    std::cout << "                         SYMBOL TABLE\n";
    std::cout << "=============================================================================\n";
    std::cout << std::left
              << std::setw(20) << "Name"
              << std::setw(10) << "Type"
              << std::setw(12) << "Kind"
              << std::setw(8)  << "Scope"
              << std::setw(8)  << "Line"
              << std::setw(6)  << "Init"
              << std::setw(6)  << "Used"
              << "\n";
    std::cout << "-----------------------------------------------------------------------------\n";

    for (const auto& scope : scopes_) {
        std::cout << "  [Scope: " << scope.name
                  << "  level=" << scope.level << "]\n";
        for (const auto& [nm, sym] : scope.symbols) {
            std::string typeStr = dataTypeToString(sym.type);
            if (sym.kind == SymbolKind::FUNCTION) {
                typeStr = dataTypeToString(sym.returnType) + "()";
            }
            std::cout << std::left
                      << "  " << std::setw(18) << sym.name
                      << std::setw(10) << typeStr
                      << std::setw(12) << symbolKindToString(sym.kind)
                      << std::setw(8)  << sym.scopeLevel
                      << std::setw(8)  << sym.line
                      << std::setw(6)  << (sym.isInitialized ? "yes" : "no")
                      << std::setw(6)  << (sym.isUsed        ? "yes" : "no")
                      << "\n";
        }
    }
    std::cout << "=============================================================================\n\n";
}

// ---------------------------------------------------------------------------
// getAllSymbols
// ---------------------------------------------------------------------------
std::vector<SymbolInfo> SymbolTable::getAllSymbols() const {
    std::vector<SymbolInfo> result;
    for (const auto& scope : scopes_)
        for (const auto& [nm, sym] : scope.symbols)
            result.push_back(sym);
    return result;
}
