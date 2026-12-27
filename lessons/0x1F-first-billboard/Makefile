# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x1F of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# draws billboards in a 3D scene, and runs it.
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
  BIN := billboard.exe
else
  BIN := billboard
endif
# Test executables
TEST := build/billboard_test build/grid_test build/walk_test build/art_test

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

# Test rules (no window is opened)
build/billboard_test: tests/billboard_test.c src/billboard.c src/billboard.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/billboard_test.c src/billboard.c \
	  -o $@ $(LDFLAGS)

build/grid_test: tests/grid_test.c src/grid.c src/grid.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/grid_test.c src/grid.c -o $@ $(LDFLAGS)

build/walk_test: tests/walk_test.c src/walk.c src/walk.h src/camera3d.c \
                 src/camera3d.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/walk_test.c src/walk.c \
	  src/camera3d.c -o $@ $(LDFLAGS)

build/art_test: tests/art_test.c src/art.c src/art.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/art_test.c src/art.c -o $@ $(LDFLAGS)

# Test target
test: $(TEST)
	./build/billboard_test
	./build/grid_test
	./build/walk_test
	./build/art_test

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
