# Mini C-like Compiler

A fully integrated mini-compiler for a restricted subset of C, written in **C++17**.

---

## Features

| Phase | Module | Description |
|-------|--------|-------------|
| **Lexical Analysis** | `lexer.cpp` | Tokenises source into a typed token stream, handles `//` and `/* */` comments, escape sequences, all operators |
| **Syntax Analysis** | `parser.cpp` | Recursive-descent LL parser builds a full AST; panic-mode error recovery |
| **Semantic Analysis** | `semantic.cpp` | Type checking, scope resolution, declaration-before-use, function signature validation, implicit int→float promotion |
| **Symbol Table** | `symbol_table.cpp` | Nested scope stack; tracks name, type, kind, init state, usage |
| **Error Handling** | `error_handler.cpp` | Categorised warnings/errors/fatals with line/column info, coloured terminal output |
| **Code Generation** | `codegen.cpp` | Three-Address Code (TAC) intermediate representation |

---

## Supported Language Features

```c
// Data types
int   float   bool   void

// Control structures
if (cond) { ... } else { ... }
while (cond) { ... }
for (init; cond; incr) { ... }
break;   continue;

// Functions (including recursion)
int factorial(int n) { ... }

// I/O
cin >> variable;
cout << expression;

// Operators
+  -  *  /  %          // arithmetic
==  !=  <  <=  >  >=   // relational
&&  ||  !               // logical
=  +=  -=  *=  /=      // assignment
++  --                  // increment/decrement

// Comments
// single-line
/* multi-line */
```

---

## Project Structure

```
Compiler/
├── src/
│   ├── token.h            Token types + Token struct
│   ├── error_handler.h/cpp  Diagnostics with coloured output
│   ├── symbol_table.h/cpp   Nested scope symbol table
│   ├── ast.h              AST node definitions (Expr, Stmt)
│   ├── lexer.h/cpp        Lexical analyser
│   ├── parser.h/cpp       Recursive-descent parser
│   ├── semantic.h/cpp     Semantic analyser
│   ├── codegen.h/cpp      TAC code generator
│   └── main.cpp           Compiler driver (CLI)
├── tests/
│   ├── test_valid.c       Valid programs — should compile cleanly
│   └── test_invalid.c     Invalid programs — should produce errors
├── CMakeLists.txt         CMake build (requires CMake ≥ 3.16)
├── Makefile               GNU Make build
├── build.bat              Windows batch build script
└── README.md
```

---

## Build Instructions

### Option A — MinGW / MSYS2 (Windows, recommended)

1. Install [MSYS2](https://www.msys2.org/)
2. In the MSYS2 terminal:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc
   ```
3. Add `C:\msys64\ucrt64\bin` to your Windows PATH
4. Open **PowerShell / CMD** in the project root:
   ```
   build.bat           # Release build
   build.bat run       # Build + run test_valid.c
   build.bat run_invalid  # Build + run test_invalid.c
   ```

### Option B — CMake (any platform with CMake + g++ or MSVC)

```bash
cmake -S . -B build
cmake --build build
```

### Option C — GNU Make

```bash
make          # Release build
make run      # Build + run valid test
make invalid  # Build + run invalid test
make clean    # Remove build artefacts
```

---

## Running the Compiler

```
minicompiler <source.c> [options]

Options:
  --tokens      Print token stream
  --symtable    Print symbol table
  --tac         Print Three-Address Code (default)
  --no-tac      Suppress TAC output
  --all         Enable all output
```

### Example

```
minicompiler tests/test_valid.c --all
minicompiler tests/test_invalid.c --all
```

---

## Sample Output

```
=============================================================================
         Mini C-like Compiler  —  All Phases Integrated
  Phases: Lexer | Parser | Semantic Analyser | TAC Code Generator
=============================================================================

Source file : tests/test_valid.c

[ Phase 1 ] Lexical Analysis ... OK
[ Phase 2 ] Syntax Analysis   ... OK
[ Phase 3 ] Semantic Analysis ... OK
[ Phase 4 ] Code Generation   ... OK

[SUCCESS] Compilation completed successfully.
```

---

## Error Detection Examples

The compiler catches and reports:

- **Undeclared variables** — `Undeclared identifier 'z'`
- **Type mismatches** — `Cannot assign 'float' to variable 'a' of type 'int'`
- **Redeclaration** — `Variable 'x' already declared in this scope`
- **Wrong argument count** — `Function 'add' called with 3 arguments, but expects 2`
- **Return type mismatch** — `Return type mismatch: expected 'int', got 'bool'`
- **break/continue outside loop** — `'break' used outside loop`
- **Uninitialized variable use** — `[WARNING] Variable 'x' used before initialisation`
- **Modulo on float** — `Operator '%' not valid for float operands`

---

## Grammar Summary (BNF)

```
Program      → TopLevelDecl* EOF
TopLevelDecl → FunctionDef | VarDecl
FunctionDef  → Type ID '(' ParamList ')' Block
ParamList    → (Param (',' Param)*)?
Param        → Type ID
Block        → '{' Stmt* '}'
Stmt         → VarDeclStmt | IfStmt | WhileStmt | ForStmt
             | ReturnStmt | BreakStmt | ContinueStmt
             | InputStmt | OutputStmt | ExprStmt | Block
Expr         → Assignment → LogOr → LogAnd → Equality
             → Relational → Addition → Multiply
             → Unary → Postfix → Primary
```

---

## Authors

Group project — Compiler Design Course
