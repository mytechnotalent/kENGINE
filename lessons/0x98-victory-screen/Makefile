# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x98 of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# shows victory and defeat screens, and runs it.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 23, 2026
# UPDATE DATE: December 23, 2026
# =============================================================

# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# raylib location: Homebrew on macOS, pkg-config elsewhere
RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
INCLUDES := $(if $(RAYLIB),-I$(RAYLIB)/include,$(shell pkg-config --cflags raylib))
LDFLAGS := $(if $(RAYLIB),-L$(RAYLIB)/lib -lraylib,$(shell pkg-config --libs raylib))

# Sources and header dependencies
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := victory.exe
else
  BIN := victory
endif
# Test executable
TEST := build/result_test

# Phony targets
.PHONY: all clean run test

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Folder for the test binary
build:
	mkdir -p build

# Test rule (no window is opened)
$(TEST): tests/result_test.c src/result.c src/result.h src/gamestate.c src/gamestate.h src/health.c src/health.h src/types.c src/types.h src/boss.c src/boss.h src/life.c src/life.h src/diff.c src/diff.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/result_test.c src/result.c src/gamestate.c src/health.c src/types.c src/boss.c src/life.c src/diff.c -o $(TEST) $(LDFLAGS)

# Test target
test: $(TEST)
	./$(TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
