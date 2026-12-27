/**
 * @file assets_test.c
 * @brief Tests for asset classification and naming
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

#include "assets.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Extensions come from the file name, not the directory
 *
 * @param none
 * @return none
 */
static void test_ext(void) {
  assert(strcmp(asset_ext("src/main.c"), "c") == 0);
  assert(strcmp(asset_ext("noext"), "") == 0);
  assert(strcmp(asset_ext("a.dir/file"), "") == 0);
  assert(strcmp(asset_ext("x.tar.gz"), "gz") == 0);
  assert(strcmp(asset_ext("a.b/c.d"), "d") == 0);
}

/**
 * @brief Known extensions map to kinds, unknown ones are binary
 *
 * @param none
 * @return none
 */
static void test_kind(void) {
  assert(asset_kind("wall.png") == ASSET_IMAGE);
  assert(asset_kind("shot.ogg") == ASSET_AUDIO);
  assert(asset_kind("main.c") == ASSET_TEXT);
  assert(asset_kind("imp.aseprite") == ASSET_BINARY);
  assert(asset_kind("unknown") == ASSET_BINARY);
}

/**
 * @brief Uppercase and spaces are rejected
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  assert(asset_name_ok("src/main.c"));
  assert(asset_name_ok("wall_brick-a1.png"));
  assert(!asset_name_ok("Assets/Wall.PNG"));
  assert(!asset_name_ok("wall a.png"));
}

/**
 * @brief Anything outside a-z, 0-9 and _ - . / is rejected
 *
 * @param none
 * @return none
 */
static void test_strange(void) {
  assert(!asset_name_ok("wall(1).png"));
  assert(!asset_name_ok("wall\t1.png"));
  assert(!asset_name_ok("caf\xc3\xa9.png"));
  assert(!asset_name_ok("a&b.wav"));
}

/**
 * @brief Well-known names keep their capitals, their folders do not
 *
 * @param none
 * @return none
 */
static void test_standard(void) {
  assert(asset_name_ok("README.md"));
  assert(asset_name_ok("tools/Makefile"));
  assert(!asset_name_ok("Tools/Makefile"));
  assert(!asset_name_ok("MyMakefile"));
}

/**
 * @brief Kind names are stable and invalid kinds are safe
 *
 * @param none
 * @return none
 */
static void test_kind_name(void) {
  assert(strcmp(asset_kind_name(ASSET_AUDIO), "audio") == 0);
  assert(strcmp(asset_kind_name((asset_kind_t)99), "?") == 0);
}

int main(void) {
  test_ext(), test_kind();
  test_name(), test_strange(), test_standard(), test_kind_name();
  return 0;
}
