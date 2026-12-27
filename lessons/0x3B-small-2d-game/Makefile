# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x3B of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into a small 2D game,
# and runs it.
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
  BIN := smallgame.exe
else
  BIN := smallgame
endif
# Test executables
TEST := build/rules_test
WORLD_TEST := build/world_test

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
$(TEST): tests/rules_test.c src/rules.c src/rules.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/rules_test.c src/rules.c -o $(TEST)

# World test rule (no window is opened)
$(WORLD_TEST): tests/world_test.c src/world.c src/world.h src/rules.c \
               src/rules.h src/eventq.c src/eventq.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/world_test.c src/world.c \
	  src/rules.c src/eventq.c -o $(WORLD_TEST) $(LDFLAGS)

# Test target
test: $(TEST) $(WORLD_TEST)
	./$(TEST)
	./$(WORLD_TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
