## ============================================================
## Makefile — Mini-Compiler (MinGW / MSYS2 / Linux / macOS)
## Usage:
##   make          — Build release
##   make debug    — Build with debug symbols
##   make clean    — Remove build artefacts
##   make run      — Build and test with test_valid.c
##   make invalid  — Build and test with test_invalid.c
## ============================================================

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wno-unused-parameter
INCLUDES := -Isrc
OUTDIR   := build
TARGET   := $(OUTDIR)/minicompiler

SRCS := src/main.cpp \
        src/error_handler.cpp \
        src/symbol_table.cpp \
        src/lexer.cpp \
        src/parser.cpp \
        src/semantic.cpp \
        src/codegen.cpp

OBJS := $(patsubst src/%.cpp, $(OUTDIR)/%.o, $(SRCS))

# Windows executable extension
ifeq ($(OS),Windows_NT)
    TARGET := $(OUTDIR)/minicompiler.exe
    RM     := del /q /f
    RMDIR  := rmdir /s /q
else
    RM     := rm -f
    RMDIR  := rm -rf
endif

# ---- Default: Release build ----
.PHONY: all
all: CXXFLAGS += -O2
all: $(TARGET)
	@echo Build complete: $(TARGET)

# ---- Debug build ----
.PHONY: debug
debug: CXXFLAGS += -g -O0 -DDEBUG
debug: $(TARGET)
	@echo Debug build complete: $(TARGET)

# ---- Link ----
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

# ---- Compile each source ----
$(OUTDIR)/%.o: src/%.cpp | $(OUTDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# ---- Create build dir ----
$(OUTDIR):
	mkdir $(OUTDIR)

# ---- Run valid test ----
.PHONY: run
run: all
	@echo.
	@echo === Running test_valid.c ===
	$(TARGET) tests/test_valid.c --all

# ---- Run invalid test ----
.PHONY: invalid
invalid: all
	@echo.
	@echo === Running test_invalid.c (errors expected) ===
	$(TARGET) tests/test_invalid.c --all

# ---- Clean ----
.PHONY: clean
clean:
	$(RMDIR) $(OUTDIR)
