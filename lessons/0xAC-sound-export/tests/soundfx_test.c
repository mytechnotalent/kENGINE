/**
 * @file soundfx_test.c
 * @brief Tests for sound export manifest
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "soundfx.h"
#include <assert.h>
#include <string.h>

/**
 * @brief A fresh manifest is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  sfx_manifest_t m;
  sfx_init(&m);
  assert(m.count == 0);
  assert(!sfx_valid(&m));
}

/**
 * @brief Add and find a slot
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  sfx_manifest_t m;
  sfx_init(&m);
  assert(sfx_add(&m, "shot", "assets/sfx/shot.ogg"));
  assert(sfx_find(&m, "shot") == 0);
  assert(strcmp(sfx_path(&m, "shot"), "assets/sfx/shot.ogg") == 0);
}

/**
 * @brief Missing name returns empty path
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  sfx_manifest_t m;
  sfx_init(&m);
  assert(sfx_find(&m, "nope") == -1);
  assert(strcmp(sfx_path(&m, "nope"), "") == 0);
}

/**
 * @brief OGG extension is checked
 *
 * @param none
 * @return none
 */
static void test_ogg(void) {
  assert(sfx_is_ogg("shot.ogg"));
  assert(!sfx_is_ogg("shot.wav"));
  assert(!sfx_is_ogg(NULL));
}

/**
 * @brief Bad entries are rejected
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  sfx_manifest_t m;
  sfx_init(&m);
  assert(!sfx_add(&m, NULL, "a.ogg"));
  assert(!sfx_add(&m, "x", ""));
  assert(!sfx_add(&m, "", "a.ogg"));
}

/**
 * @brief Non-ogg path makes manifest invalid
 *
 * @param none
 * @return none
 */
static void test_invalid_manifest(void) {
  sfx_manifest_t m;
  sfx_init(&m);
  sfx_add(&m, "shot", "assets/sfx/shot.wav");
  assert(!sfx_valid(&m));
}

/**
 * @brief The four exported sounds are OGG files
 *
 * @param none
 * @return none
 */
static void test_files(void) {
  assert(sfx_file_ok("assets/sfx/shot.ogg"));
  assert(sfx_file_ok("assets/sfx/hit.ogg"));
  assert(sfx_file_ok("assets/sfx/pickup.ogg"));
  assert(sfx_file_ok("assets/sfx/door.ogg"));
}

/**
 * @brief A missing file and a file with other content are refused
 *
 * @param none
 * @return none
 */
static void test_bad_files(void) {
  assert(!sfx_file_ok("assets/sfx/ghost.ogg"));
  assert(!sfx_file_ok("Makefile"));
  assert(!sfx_file_ok(NULL));
}

/**
 * @brief A second slot with the same name and a path that is too long are
 * refused
 *
 * @param none
 * @return none
 */
static void test_no_doubles(void) {
  sfx_manifest_t m;
  char path[200];
  memset(path, 'x', sizeof(path)), path[199] = '\0';
  sfx_init(&m);
  assert(sfx_add(&m, "shot", "a.ogg") && !sfx_add(&m, "shot", "b.ogg"));
  assert(!sfx_add(&m, "long", path) && m.count == 1);
}

int main(void) {
  test_init(), test_add();
  test_missing(), test_ogg();
  test_bad(), test_invalid_manifest();
  test_files(), test_bad_files();
  test_no_doubles();
  return 0;
}
