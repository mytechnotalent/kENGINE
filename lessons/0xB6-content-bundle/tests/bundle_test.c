/**
 * @file bundle_test.c
 * @brief Tests for content bundles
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

#include "bundle.h"
#include "pack.h"
#include "pack_io.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Add text works
 *
 * @param none
 * @return none
 */
static void test_add_text(void) {
  pack_t p;
  pack_init(&p);
  assert(bundle_add_text(&p, "a.txt", "hello"));
  assert(pack_get(&p, 0)->size == 5);
}

/**
 * @brief Null text is rejected
 *
 * @param none
 * @return none
 */
static void test_null(void) {
  pack_t p;
  pack_init(&p);
  assert(!bundle_add_text(&p, "a.txt", NULL));
}

/**
 * @brief Bundle round trip works
 *
 * @param none
 * @return none
 */
static void test_round_trip(void) {
  pack_t src, dst;
  uint8_t buf[256];
  pack_init(&src);
  bundle_add_text(&src, "items.txt", "item potion 25\n");
  size_t n = pack_write(&src, buf, sizeof(buf));
  assert(n > 0 && pack_read(&dst, buf, n) && dst.count == 1);
}

/**
 * @brief Text comes back unchanged
 *
 * @param none
 * @return none
 */
static void test_get_text(void) {
  static pack_t p;
  char text[16];
  pack_init(&p);
  assert(bundle_add_text(&p, "a.txt", "hello"));
  assert(bundle_get_text(&p, "a.txt", text, sizeof(text)));
  assert(strcmp(text, "hello") == 0);
}

/**
 * @brief Text that does not fit in the buffer is refused
 *
 * @param none
 * @return none
 */
static void test_small_buffer(void) {
  static pack_t p;
  char text[5];
  pack_init(&p);
  bundle_add_text(&p, "a.txt", "hello");
  assert(!bundle_get_text(&p, "a.txt", text, sizeof(text)));
  assert(!bundle_get_text(&p, "nope", text, sizeof(text)));
}

/**
 * @brief A text of 65541 characters is refused, not cut to 5
 *
 * @param none
 * @return none
 */
static void test_huge_text(void) {
  static pack_t p;
  static char text[65542];
  memset(text, 'x', 65541);
  pack_init(&p);
  assert(!bundle_add_text(&p, "huge.txt", text) && p.count == 0);
}

/**
 * @brief Real files go into the bundle, a missing one does not
 *
 * @param none
 * @return none
 */
static void test_files(void) {
  static pack_t p;
  pack_init(&p);
  assert(bundle_add_file(&p, "items.txt", "assets/items.txt"));
  assert(bundle_add_file(&p, "shot.ogg", "assets/sfx/shot.ogg"));
  assert(!bundle_add_file(&p, "ghost", "assets/ghost.txt") && p.count == 2);
  assert(memcmp(pack_data(&p, pack_get(&p, 1)), "OggS", 4) == 0);
}

int main(void) {
  test_add_text(), test_null();
  test_round_trip(), test_get_text();
  test_small_buffer(), test_huge_text();
  test_files();
  return 0;
}
