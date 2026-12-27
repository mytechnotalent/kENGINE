# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x2E of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# packs glyph rectangles into an atlas, and runs it.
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
  BIN := packing.exe
else
  BIN := packing
endif
# Test executables
TEST := build/packer_test
ATLAS_TEST := build/atlas_test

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
$(TEST): tests/packer_test.c src/packer.c src/packer.h | build
	$(CC) $(CFLAGS) -Isrc tests/packer_test.c src/packer.c -o $(TEST)

# Atlas test rule (images live in main memory, so no window is opened)
$(ATLAS_TEST): tests/atlas_test.c src/atlas.c src/atlas.h src/packer.c \
               src/packer.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/atlas_test.c src/atlas.c \
	  src/packer.c -o $(ATLAS_TEST) $(LDFLAGS)

# Test target
test: $(TEST) $(ATLAS_TEST)
	./$(TEST)
	./$(ATLAS_TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
