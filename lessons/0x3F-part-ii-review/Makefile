# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x3F of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into the engine tour,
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
  BIN := tour.exe
else
  BIN := tour
endif
# Test executable
TEST := build/tour_test
SQUARE_TEST := build/square_test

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
$(TEST): tests/tour_test.c src/tour.c src/tour.h | build
	$(CC) $(CFLAGS) -Isrc tests/tour_test.c src/tour.c -o $(TEST)

# Square test rule (no window is opened)
$(SQUARE_TEST): tests/square_test.c src/square.c src/square.h src/mat3.c \
                src/mat3.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/square_test.c src/square.c \
	  src/mat3.c -o $(SQUARE_TEST)

# Test target
test: $(TEST) $(SQUARE_TEST)
	./$(TEST)
	./$(SQUARE_TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
