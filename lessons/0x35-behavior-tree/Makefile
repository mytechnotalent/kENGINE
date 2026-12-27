# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x35 of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# runs a guard AI behavior tree, and runs it.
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
  BIN := behaviortree.exe
else
  BIN := behaviortree
endif
# Test executables
ENEMY_TEST := build/enemy_test
TEST := build/bt_test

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
$(TEST): tests/bt_test.c src/bt.c src/bt.h | build
	$(CC) $(CFLAGS) -Isrc tests/bt_test.c src/bt.c -o $(TEST)

# Enemy test rule (no window is opened)
$(ENEMY_TEST): tests/enemy_test.c src/enemy.c src/enemy.h src/bt.c \
               src/bt.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/enemy_test.c src/enemy.c \
	  src/bt.c -o $(ENEMY_TEST) $(LDFLAGS)

# Test target
test: $(TEST) $(ENEMY_TEST)
	./$(TEST)
	./$(ENEMY_TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
