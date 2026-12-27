# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0xFC of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable, and
# every file in tests/ and tools/ into a program in build/.
#
# AUTHOR: Kevin Thomas
# CREATION DATE: December 26, 2026
# UPDATE DATE: December 26, 2026
# =============================================================

# Compiler: clang when available, otherwise the system C compiler
CC := $(if $(shell command -v clang 2>/dev/null),clang,cc)
CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic

# raylib location: Homebrew on macOS, pkg-config elsewhere
RAYLIB ?= $(shell brew --prefix raylib 2>/dev/null)
INCLUDES := $(if $(RAYLIB),-I$(RAYLIB)/include,$(shell pkg-config --cflags raylib))
LDFLAGS := $(if $(RAYLIB),-L$(RAYLIB)/lib -lraylib,$(shell pkg-config --libs raylib)) -lm

# Sources; LIB is everything a test may use, without the window code
SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
LIB := $(filter-out src/main.c src/game.c,$(SRC))

# Programs that are not the game
TESTS := $(patsubst tests/%.c,build/%,$(wildcard tests/*_test.c))
TOOLS := $(patsubst tools/%.c,build/%,$(wildcard tools/*.c))

# Executable (Windows needs the .exe suffix)
ifeq ($(OS),Windows_NT)
  BIN := bag.exe
else
  BIN := bag
endif

# Phony targets
.PHONY: all clean run test report

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Folder for tests and tools
build:
	mkdir -p build

# Test rule (no window is opened)
build/%_test: tests/%_test.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)

# Tool rule (no window is opened)
build/%: tools/%.c $(LIB) $(HEADERS) | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc $< $(LIB) -o $@ $(LDFLAGS)

# Test target: run every test
test: $(TESTS)
	@for t in $(TESTS); do ./$$t || exit 1; done

# Report target: run every tool
report: $(TOOLS)
	@for t in $(TOOLS); do ./$$t || exit 1; done

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)

# The buggy program, with names and line numbers for the debugger
BUGGY := examples/bag_buggy.c
build/buggy: $(BUGGY) | build
	$(CC) -std=c11 -O0 -g -Wall -Wextra $< -o $@

# The same with the checks of the compiler built in
build/asan: $(BUGGY) | build
	$(CC) -std=c11 -O0 -g -fsanitize=address $< -o $@

build/ubsan: $(BUGGY) | build
	$(CC) -std=c11 -O0 -g -fsanitize=undefined $< -o $@

# Debug targets: a session in lldb, two checkers, and the search for leaks
.PHONY: debug asan ubsan leaks
debug: build/buggy
	lldb --batch --no-lldbinit --source examples/session.lldb $<

asan ubsan: %: build/%
	-./$<

leaks: build/buggy
	-leaks --quiet --atExit -- ./$<
