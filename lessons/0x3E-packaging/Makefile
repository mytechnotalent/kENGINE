# =============================================================
# FILE: Makefile
#
# DESCRIPTION:
# Build Lesson 0x3E of the kENGINE book with clang and raylib.
#
# BRIEF:
# Builds the game and the bundle tool, and can pack the game
# into a double-clickable macOS .app.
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
PACK_SRC := tools/main.c tools/pack.c src/plist.c
PACK_HDR := tools/pack.h src/plist.h

# Executables
GAME := gamebin
PACK := pack
# Bundle produced by "make app"
APP := build/kENGINE.app
# Test executables
TEST := build/plist_test
PACK_TEST := build/pack_test

# Phony targets
.PHONY: all clean run test bundle app

# Default target
all: $(GAME) $(PACK)

# Game executable
$(GAME): $(SRC) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) $(SRC) -o $(GAME) $(LDFLAGS)

# Bundle tool
$(PACK): $(PACK_SRC) $(PACK_HDR)
	$(CC) $(CFLAGS) -Isrc -Itools $(PACK_SRC) -o $(PACK)

# Run the game directly
run: $(GAME)
	./$(GAME)

# Pack the game into a signed .app
bundle: $(GAME) $(PACK) | build
	./$(PACK) $(APP) ./$(GAME)
	codesign --force --sign - $(APP)

# Pack the game and open it like a double click
app: bundle
	open $(APP)

# Folder for the test binary
build:
	mkdir -p build

# Test rule (no window is opened)
$(TEST): tests/plist_test.c src/plist.c src/plist.h | build
	$(CC) $(CFLAGS) -Isrc tests/plist_test.c src/plist.c -o $(TEST)

# Pack test rule (builds real bundles inside build/)
$(PACK_TEST): tests/pack_test.c tools/pack.c tools/pack.h src/plist.c \
              src/plist.h | build
	$(CC) $(CFLAGS) -Isrc -Itools tests/pack_test.c tools/pack.c src/plist.c \
	  -o $(PACK_TEST)

# Test target
test: $(TEST) $(PACK_TEST)
	./$(TEST)
	./$(PACK_TEST)

# Clean target
clean:
	rm -rf build $(GAME) $(PACK)
