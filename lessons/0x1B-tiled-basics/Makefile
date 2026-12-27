# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x1B of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# draws a Tiled map, and runs it.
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
  BIN := tiled.exe
else
  BIN := tiled
endif
# Test executables
TEST := build/json_test build/map_test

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
build/json_test: tests/json_test.c src/json.c src/json.h | build
	$(CC) $(CFLAGS) -Isrc tests/json_test.c src/json.c -o $@

build/map_test: tests/map_test.c src/map.c src/map.h src/json.c src/json.h \
                src/textfile.c src/textfile.h | build
	$(CC) $(CFLAGS) -Isrc tests/map_test.c src/map.c src/json.c \
	  src/textfile.c -o $@

# Test target
test: $(TEST)
	./build/json_test
	./build/map_test

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
