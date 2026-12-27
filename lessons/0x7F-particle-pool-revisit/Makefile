# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x7F of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# runs a full particle system, and runs it.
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
  BIN := psys.exe
else
  BIN := psys
endif
# Test executable
TEST := build/psys_test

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
$(TEST): tests/psys_test.c src/psys.c src/psys.h src/emitter.c src/emitter.h \
         src/rng.c src/rng.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/psys_test.c src/psys.c \
	  src/emitter.c src/rng.c -o $(TEST) $(LDFLAGS)

# Test target
test: $(TEST)
	./$(TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
