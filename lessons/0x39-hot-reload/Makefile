# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x39 of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# reloads settings while running, and runs it.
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
  BIN := hotreload.exe
else
  BIN := hotreload
endif
# Test executables
TEST := build/watcher_test
SETTINGS_TEST := build/settings_test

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
$(TEST): tests/watcher_test.c src/watcher.c src/watcher.h | build
	$(CC) $(CFLAGS) -Isrc tests/watcher_test.c src/watcher.c -o $(TEST)

# Settings test rule (no window is opened)
$(SETTINGS_TEST): tests/settings_test.c src/settings.c src/settings.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/settings_test.c src/settings.c \
	  -o $(SETTINGS_TEST)

# Test target
test: $(TEST) $(SETTINGS_TEST)
	./$(TEST)
	./$(SETTINGS_TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
