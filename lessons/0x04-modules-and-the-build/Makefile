# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x04 of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# demonstrates modules and linkage, and runs it.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 21, 2026
# UPDATE DATE: December 21, 2026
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
  BIN := modules.exe
else
  BIN := modules
endif
# Test executables
TEST := build/counter_test build/math2d_test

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

# Test rules (no window is opened)
build/counter_test: tests/counter_test.c src/counter.c src/counter.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/counter_test.c src/counter.c -o $@

build/math2d_test: tests/math2d_test.c src/math2d.c src/math2d.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/math2d_test.c src/math2d.c -o $@

# Test target
test: $(TEST)
	./build/counter_test
	./build/math2d_test

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
