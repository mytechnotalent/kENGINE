/**
 * @file safepath_test.c
 * @brief Tests for names that must stay inside a folder
 * @author Kevin Thomas
 * @date December 26, 2026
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

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include "safepath.h"
#include "raylib.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <unistd.h>
#endif

// Folder that must not be left, and a file next to it.
#define BOX "build/safe"
#define ROOT "build/safe/root"
#define SECRET "build/safe/secret.txt"

// Names that must be refused, whatever the disk looks like.
static const char *const BAD[] = {"",
                                  "/etc/passwd",
                                  "//server/file",
                                  "..",
                                  "../secret.txt",
                                  "maps/../../secret.txt",
                                  "maps/..",
                                  "./a.txt",
                                  "maps/./a.txt",
                                  "maps//a.txt",
                                  "maps/",
                                  ".hidden",
                                  "..\\secret.txt",
                                  "maps\\a.txt",
                                  "C:/secret.txt",
                                  "C:secret.txt",
                                  "~/secret.txt",
                                  "a b.txt",
                                  "a\n.txt",
                                  "%2e%2e/secret.txt",
                                  "caf\xc3\xa9.txt"};
// Names that are fine.
static const char *const GOOD[] = {"a.txt", "maps/level1.json", "sfx/a-b_C.ogg",
                                   "a..b", "x/y/z"};

/**
 * @brief Every bad name is refused before the disk is asked
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  char out[SAFE_PATH];
  for (size_t i = 0; i < sizeof(BAD) / sizeof(BAD[0]); ++i) {
    assert(!safepath_name(BAD[i]));
    assert(safepath_file(ROOT, BAD[i], out) == SAFE_BAD && out[0] == '\0');
  }
}

/**
 * @brief Good names are accepted up to the longest one
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  char full[SAFE_NAME + 1];
  for (size_t i = 0; i < sizeof(GOOD) / sizeof(GOOD[0]); ++i)
    assert(safepath_name(GOOD[i]));
  memset(full, 'a', SAFE_NAME), full[SAFE_NAME] = '\0';
  assert(!safepath_name(full) && safepath_name(full + 1));
}

/**
 * @brief Make the folder, a file inside and a secret outside
 *
 * @param none
 * @return none
 */
static void build(void) {
  assert(MakeDirectory(ROOT "/maps") == 0);
  assert(SaveFileText(ROOT "/maps/a.txt", "inside"));
  assert(SaveFileText(SECRET, "outside"));
}

/**
 * @brief Files and folders are told apart, and missing ones are noticed
 *
 * @param none
 * @return none
 */
static void test_disk(void) {
  char out[SAFE_PATH];
  assert(safepath_folder(ROOT, "maps", out) == SAFE_OK);
  assert(safepath_file(ROOT, "maps", out) == SAFE_KIND);
  assert(safepath_file(ROOT, "maps/b.txt", out) == SAFE_MISSING);
  assert(safepath_file(ROOT, "maps/a.txt/b", out) == SAFE_KIND);
  assert(safepath_file(ROOT, "maps/a.txt", out) == SAFE_OK);
}

/**
 * @brief Without a root nothing is found, not even in the folder "/"
 *
 * @param none
 * @return none
 */
static void test_root(void) {
  char out[SAFE_PATH], root[SAFE_PATH];
  assert(safepath_file("", "etc/passwd", out) == SAFE_BAD);
  memset(root, 'r', sizeof(root)), root[sizeof(root) - 1] = '\0';
  assert(safepath_file(root, "a.txt", out) == SAFE_BAD && out[0] == '\0');
}

#ifndef _WIN32
/**
 * @brief Expect a name inside the folder to be refused as a link
 *
 * @param name name
 * @return none
 */
static void expect_link(const char *name) {
  char out[SAFE_PATH];
  assert(safepath_name(name));
  assert(safepath_file(ROOT, name, out) == SAFE_LINK && out[0] == '\0');
}

/**
 * @brief A linked file and a linked folder are refused
 *
 * Both really lead to the secret, which the test proves first.
 *
 * @param none
 * @return none
 */
static void test_signs(void) {
  unlink(ROOT "/file"), unlink(ROOT "/up"), unlink(ROOT "/twin");
  assert(symlink("../secret.txt", ROOT "/file") == 0);
  assert(symlink("..", ROOT "/up") == 0);
  assert(FileExists(ROOT "/file") && FileExists(ROOT "/up/secret.txt"));
  expect_link("file"), expect_link("up/secret.txt");
}

/**
 * @brief A second name for the secret is refused, too
 *
 * It is made last. As long as it exists, the secret counts as linked, and the
 * other test could not fail.
 *
 * @param none
 * @return none
 */
static void test_links(void) {
  test_signs();
  assert(link(SECRET, ROOT "/twin") == 0);
  expect_link("twin"), unlink(ROOT "/twin");
}
#else
/**
 * @brief Making links needs special rights on Windows, so nothing is tested
 *
 * @param none
 * @return none
 */
static void test_links(void) { puts("safepath: links NOT TESTED"); }
#endif

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  build(), test_bad(), test_good(), test_disk(), test_root(), test_links();
  puts("safepath: 21 bad names, two kinds of links and a twin are refused");
  return 0;
}
