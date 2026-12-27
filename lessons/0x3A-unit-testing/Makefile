# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x3A of the kENGINE book with clang.
#
# BRIEF:
# Compiles every source file in src/ into the demo test
# runner, and runs the framework's own tests.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 22, 2026
# UPDATE DATE: December 22, 2026
# =============================================================

# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# Sources and header dependencies
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := suite.exe
else
  BIN := suite
endif
# Test executable
TEST := build/testkit_test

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
$(TEST): tests/testkit_test.c src/testkit.c src/testkit.h | build
	$(CC) $(CFLAGS) -Isrc tests/testkit_test.c src/testkit.c -o $(TEST)

# Test target
test: $(TEST)
	./$(TEST)

# Run target: exits nonzero if any demo check fails
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
