// =============================================================================
// test_recovery.c  —  Error Recovery demonstration for the Mini C-like Compiler
// =============================================================================
// PURPOSE  : Show that the compiler can DETECT, REPORT, and RECOVER from
//            syntax errors without crashing, allowing later errors to also
//            be reported in a SINGLE compilation pass.
//
// RECOVERY STRATEGIES DEMONSTRATED:
//   1. PANIC-MODE  — triggered at the top level when a non-declaration is
//                    found; the parser discards tokens until the next
//                    statement boundary / keyword, then continues.
//   2. PHRASE-LEVEL (missing token insertion) — missing ';' is inserted
//                    so parsing can continue from the next statement.
//   3. PHRASE-LEVEL (missing token insertion) — missing ')' in if-condition
//                    is inserted so the if-body is still parsed correctly.
//   4. PHRASE-LEVEL (dummy operand insertion) — an operator '*' with no
//                    left operand gets a dummy '0' inserted so the
//                    expression tree remains complete.
//   5. PHRASE-LEVEL — unexpected tokens are discarded and missing semicolons /
//                    dummy operands are inserted so compilation continues.
//
// EXPECTED OUTPUT:
//   Phase 1  (Lexer)          → OK
//   Phase 2  (Parser)         → FAILED  (errors reported + recovered)
//   Phase 3  (Semantic)       → OK      (partial AST still valid)
//   Phase 4  (Code Gen)       → SKIPPED (errors prevent code gen)
// =============================================================================

// ─── Recovery 1: PANIC-MODE ─────────────────────────────────────────────────
// A bare assignment at the global scope is not a valid top-level declaration.
// The parser will enter PANIC MODE, discard this line, then re-synchronize
// at the next valid function definition below.
a = 5;

// ─── After recovery: parser resumes here and parses main() correctly ─────────
int main() {

    // ─── Recovery 2: PHRASE-LEVEL — missing semicolon ────────────────────
    // The semicolon after '10' is absent.
    // Phrase-level recovery INSERTS a virtual ';' and continues.
    int a = 10

    // ─── Recovery 3: PHRASE-LEVEL — missing closing parenthesis ─────────
    // The if-condition '(a < 20' is never closed with ')'.
    // Phrase-level recovery INSERTS a virtual ')' so the body is parsed.
    if (a < 20 {
        cout << a;
    }

    // ─── Recovery 4: PHRASE-LEVEL — operator without left operand ────────
    // The expression '5 + * ' has a dangling '*' with no right operand.
    // Phrase-level recovery INSERTS dummy operand '0' for the missing value.
    int x = 5 + * ;

    // ─── Recovery 5: PHRASE-LEVEL — unexpected tokens in statement position ──
    // Invalid syntax is recovered by inserting missing semicolons and dummy
    // operands so compilation can continue.
    garbage !!! ;

    // ─── Verification: code after all recoveries still parses correctly ──
    // The following valid statements must be parsed and appear in the
    // symbol table / TAC, proving recovery left the parser in a clean state.
    int y = a + 2;
    cout << y;

    return 0;
}
