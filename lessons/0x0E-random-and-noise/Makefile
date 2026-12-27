# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x0E of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# draws random stars and smooth terrain, and runs it.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 22, 2026
# UPDATE DATE: December 22, 2026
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
  BIN := random.exe
else
  BIN := random
endif
# Test executables
TEST := build/rng_test build/noise_test

# Phony targets
.PHONY: all clean run test

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Folder for the test binaries
build:
	mkdir -p build

# Test rules (no window is opened)
build/rng_test: tests/rng_test.c src/rng.c src/rng.h | build
	$(CC) $(CFLAGS) -Isrc tests/rng_test.c src/rng.c -o $@

build/noise_test: tests/noise_test.c src/noise.c src/noise.h | build
	$(CC) $(CFLAGS) -Isrc tests/noise_test.c src/noise.c -o $@

# Test target
test: $(TEST)
	./build/rng_test
	./build/noise_test

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
