// =============================================================================
// test_invalid.c  —  INVALID test cases for the Mini C-like Compiler
// =============================================================================
// PURPOSE  : Trigger every category of semantic error the compiler must detect.
// EXPECTED : Phase 3 (Semantic Analysis) FAILS with meaningful diagnostics.
//            TAC generation is SKIPPED (errors in prior phases).
// ERRORS TESTED:
//   1. Undeclared variable
//   2. Type mismatch in initialization
//   3. Redeclaration in same scope
//   4. Wrong argument count (too many / too few)
//   5. Return type mismatch
//   6. Calling a non-function as a function
//   7. break / continue outside a loop
//   8. void function returning a value
//   9. Use of uninitialized variable (WARNING)
//  10. Modulo operator on float operands
// =============================================================================

// ─── Error 1: Undeclared variable ────────────────────────────────────────────
int testUndeclared() {
    int x = 10;
    int y = x + z;     // ERROR: 'z' was never declared
    return y;
}

// ─── Error 2: Type mismatch in initialization ────────────────────────────────
int testTypeMismatch() {
    int  a = 3.14;     // ERROR: float literal cannot initialize int
    bool b = 42;       // ERROR: int cannot initialize bool
    return a;
}

// ─── Error 3: Redeclaration in same scope ────────────────────────────────────
int testRedeclaration() {
    int x = 5;
    int x = 10;        // ERROR: 'x' already declared in this scope
    return x;
}

// ─── Error 4: Wrong argument count ───────────────────────────────────────────
int add(int a, int b) {
    return a + b;
}

int testArgCount() {
    int result = add(1, 2, 3);   // ERROR: too many arguments (expects 2, got 3)
    int r2     = add(1);         // ERROR: too few  arguments (expects 2, got 1)
    return result;
}

// ─── Error 5: Return type mismatch ───────────────────────────────────────────
int testReturnMismatch() {
    return true;       // ERROR: bool returned from int function
}

// ─── Error 6: Calling a non-function ─────────────────────────────────────────
int testCallNonFunc() {
    int x = 5;
    int y = x(10);     // ERROR: 'x' is a variable, not a function
    return y;
}

// ─── Error 7: break / continue outside loop ──────────────────────────────────
int testBreakOutsideLoop() {
    break;             // ERROR: 'break' used outside a loop
    return 0;
}

// ─── Error 8: void function returning a value ────────────────────────────────
void testVoidReturn() {
    return 42;         // ERROR: void function must not return a value
}

// ─── Error 9: Use of uninitialized variable (WARNING) ────────────────────────
int testUninitialized() {
    int x;             // declared but NOT initialized
    int y = x + 1;    // WARNING: 'x' used before initialization
    return y;
}

// ─── Error 10: Modulo on float operands ──────────────────────────────────────
float testFloatModulo() {
    float a = 5.0;
    float b = 2.0;
    float c = a % b;   // ERROR: '%' operator is not valid for float operands
    return c;
}
