/**
 * @file pack_test.c
 * @brief Tests that build real bundles inside build/
 * @author Kevin Thomas
 * @date 2026
 *
 * MIT License
 *
 * Copyright (c) 2026 Kevin Thomas
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "pack.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

// The file packed as if it were the game.
#define FAKE_EXE "Makefile"

/**
 * @brief Run the tool on one bundle directory
 *
 * @param dir bundle directory
 * @param exe executable to pack
 * @return exit code of the tool
 */
static int pack(char *dir, char *exe) {
  char *argv[] = {"pack", dir, exe, NULL};
  return tool_run(3, argv);
}

/**
 * @brief Whether a path exists
 *
 * @param path file or directory
 * @return true when it does
 */
static bool exists(const char *path) {
  struct stat s;
  return stat(path, &s) == 0;
}

/**
 * @brief Whether a file contains a piece of text
 *
 * @param path file, only the first 2047 bytes are read
 * @param text text
 * @return true when found
 */
static bool file_has(const char *path, const char *text) {
  char buf[2048] = {0};
  FILE *f = fopen(path, "rb");
  assert(f != NULL && fread(buf, 1, sizeof(buf) - 1, f) > 0);
  fclose(f);
  return strstr(buf, text) != NULL;
}

/**
 * @brief The tree and the plist are created
 *
 * @param none
 * @return none
 */
static void test_bundle(void) {
  assert(pack("build/Demo.app", FAKE_EXE) == 0);
  assert(exists("build/Demo.app/Contents/Resources"));
  assert(file_has("build/Demo.app/Contents/Info.plist", "com.kengine.demo<"));
}

/**
 * @brief The copy is complete and may be executed
 *
 * @param none
 * @return none
 */
static void test_exe(void) {
  struct stat from, to;
  assert(pack("build/Demo.app", FAKE_EXE) == 0);
  assert(stat(FAKE_EXE, &from) == 0);
  assert(stat("build/Demo.app/Contents/MacOS/" FAKE_EXE, &to) == 0);
  assert(to.st_size == from.st_size && (to.st_mode & 0777) == 0755);
}

/**
 * @brief A trailing slash, as typed by tab completion, changes nothing
 *
 * @param none
 * @return none
 */
static void test_slash(void) {
  assert(pack("build/Slash.app/", FAKE_EXE) == 0);
  assert(file_has("build/Slash.app/Contents/Info.plist", "com.kengine.slash<"));
}

/**
 * @brief Names that give a bad bundle id create nothing
 *
 * @param none
 * @return none
 */
static void test_bad_id(void) {
  assert(pack("build/My Game.app", FAKE_EXE) == 1);
  assert(!exists("build/My Game.app"));
}

/**
 * @brief A missing parent directory or executable is a failure
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  assert(pack("build/none/Demo.app", FAKE_EXE) == 1);
  assert(pack("build/Demo.app", "build/no_such_file") == 1);
}

int main(void) {
  test_bundle(), test_exe(), test_slash();
  test_bad_id(), test_missing();
  return 0;
}
