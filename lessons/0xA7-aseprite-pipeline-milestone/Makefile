# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0xA7 of the kENGINE book with clang and raylib.
#
# BRIEF:
# Compiles every source file in src/ into one executable that
# runs the Aseprite pipeline milestone, and runs it.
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
  BIN := pipeline.exe
else
  BIN := pipeline
endif
# Test executable
TEST := build/pipeline_test

# Phony targets
.PHONY: all art clean run test

# Default target
all: $(BIN)

# Executable rule
$(BIN): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(BIN) $(LDFLAGS)

# Folder for the test binary
build:
	mkdir -p build

# Test rule (no window is opened)
$(TEST): tests/pipeline_test.c src/pipeline.c src/pipeline.h src/palette.c src/palette.h src/tileset.c src/tileset.h src/sheet.c src/sheet.h src/weapon.c src/weapon.h src/hud.c src/hud.h src/icon.c src/icon.h src/cursor.c src/cursor.h | build
	$(CC) $(CFLAGS) $(INCLUDES) -Isrc tests/pipeline_test.c src/pipeline.c src/palette.c src/tileset.c src/sheet.c src/weapon.c src/hud.c src/icon.c src/cursor.c -o $(TEST) $(LDFLAGS)

# Test target
test: $(TEST)
	./$(TEST)

# Run target
run: $(BIN)
	./$(BIN)

# Clean target
clean:
	rm -rf build $(BIN)

# Draw the art again; needs Aseprite, the game does not
ASEPRITE ?= /Applications/Aseprite.app/Contents/MacOS/aseprite
art:
	$(ASEPRITE) -b --script assets/tiles.lua
	$(ASEPRITE) -b --script assets/imp.lua
	$(ASEPRITE) -b assets/imp.aseprite --sheet assets/imp.png \
	  --sheet-columns 4 --data assets/imp.json --format json-array \
	  --list-tags
	$(ASEPRITE) -b --script assets/shotgun.lua
	$(ASEPRITE) -b assets/shotgun.aseprite --sheet assets/shotgun.png \
	  --sheet-columns 4 > /dev/null
	$(ASEPRITE) -b --script assets/hud.lua
	$(ASEPRITE) -b --script assets/icon.lua
	$(ASEPRITE) -b --script assets/cursor.lua
