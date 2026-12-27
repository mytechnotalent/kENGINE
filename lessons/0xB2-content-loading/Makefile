# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0xB2 of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# loads content from text, and runs it.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 24, 2026
# UPDATE DATE: December 24, 2026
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
  BIN := loadcontent.exe
else
  BIN := loadcontent
endif
# Test executable
TEST := build/content_load_test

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

# Everything except the window code
MODULES := $(filter-out src/main.c src/game.c,$(SRC))

# Test rule (no window is opened)
$(TEST): tests/content_load_test.c $(MODULES) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/content_load_test.c $(MODULES) -o $(TEST) $(LDFLAGS)

# Test target
test: $(TEST)
	./$(TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
