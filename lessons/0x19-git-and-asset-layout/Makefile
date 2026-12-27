# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x19 of the kENGINE book with clang.
#
# BRIEF:
# Compiles every source file in src/ into the assetcheck
# command-line tool, and runs it on the lesson sources.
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
  BIN := assetcheck.exe
else
  BIN := assetcheck
endif
# Test executable
TEST := build/assets_test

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
$(TEST): tests/assets_test.c src/assets.c src/assets.h | build
	$(CC) $(CFLAGS) -Isrc tests/assets_test.c src/assets.c -o $(TEST)

# Test target
test: $(TEST)
	./$(TEST)

# Run target: check this lesson's own sources
run: $(BIN)
	./$(BIN) src/main.c src/tool.c src/assets.h

# Clean target
clean:
	rm -rf build $(BIN)
