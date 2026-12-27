# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x05 of the kENGINE book with clang.
#
# BRIEF:
# Compiles every source file in src/ into one debug-enabled
# executable, and runs it.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 21, 2026
# UPDATE DATE: December 21, 2026
# =============================================================

# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O0 -g -Wall -Wextra -Wpedantic

# Sources and header dependencies
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := debug.exe
else
  BIN := debug
endif
# Test executable
TEST := build/mobj_test

# Phony targets
.PHONY: all clean run test

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(SRC) -o $(BIN)

# Folder for the test binary
build:
	mkdir -p build

# Test rule
$(TEST): tests/mobj_test.c src/debug.c src/debug.h | build
	$(CC) $(CFLAGS) -Isrc tests/mobj_test.c src/debug.c -o $(TEST)

# Test target
test: $(TEST)
	./$(TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN) $(BIN).dSYM
