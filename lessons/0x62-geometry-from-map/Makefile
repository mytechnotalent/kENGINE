# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x62 of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# walks a level generated from a Tiled map, and runs it.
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
  BIN := geolevel.exe
else
  BIN := geolevel
endif
# Test executable
TEST := build/levelmesh_test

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
$(TEST): tests/levelmesh_test.c src/levelmesh.c src/levelmesh.h src/tiledmap.c \
         src/tiledmap.h src/json.c src/json.h src/sectors.c src/sectors.h \
         src/mesh.c src/mesh.h src/quad.c src/quad.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/levelmesh_test.c src/levelmesh.c \
	  src/tiledmap.c src/json.c src/sectors.c src/mesh.c src/quad.c -o $(TEST) \
	  $(LDFLAGS)

# Test target
test: $(TEST)
	./$(TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)
