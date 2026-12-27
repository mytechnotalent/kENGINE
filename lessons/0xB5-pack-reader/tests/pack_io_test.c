/**
 * @file pack_io_test.c
 * @brief Tests for package buffer IO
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

#include "pack.h"
#include "pack_io.h"
#include <assert.h>
#include <string.h>

/**
 * @brief Round trip works
 *
 * @param none
 * @return none
 */
static void test_round_trip(void) {
  pack_t src, dst;
  uint8_t buf[256];
  pack_init(&src);
  pack_add(&src, "a.txt", "hello", 5);
  size_t n = pack_write(&src, buf, sizeof(buf));
  assert(n > 0 && pack_read(&dst, buf, n) && dst.count == 1);
}

/**
 * @brief Bad magic fails
 *
 * @param none
 * @return none
 */
static void test_bad_magic(void) {
  pack_t p;
  uint8_t buf[8] = {'N', 'O', 'P', 'E', 0, 0};
  assert(!pack_read(&p, buf, sizeof(buf)));
}

/**
 * @brief Small buffer fails write
 *
 * @param none
 * @return none
 */
static void test_small(void) {
  pack_t p;
  uint8_t buf[4];
  pack_init(&p);
  pack_add(&p, "a.txt", "hi", 2);
  assert(pack_write(&p, buf, sizeof(buf)) == 0);
}

/**
 * @brief Truncated buffer fails read
 *
 * @param none
 * @return none
 */
static void test_truncated(void) {
  pack_t src, dst;
  uint8_t buf[256];
  pack_init(&src);
  pack_add(&src, "a.txt", "hello", 5);
  size_t n = pack_write(&src, buf, sizeof(buf));
  assert(!pack_read(&dst, buf, n - 2));
}

// Package file written by the tests.
#define TEST_PATH "build/test.kpk"

/**
 * @brief Build a package with two entries of different sizes
 *
 * @param p package
 * @return none
 */
static void make_two(pack_t *p) {
  pack_init(p);
  pack_add(p, "items.txt", "item medkit 25\n", 15);
  pack_add(p, "raw.bin", "\0\1\2\3", 4);
}

/**
 * @brief Check that a package holds the two entries of make_two
 *
 * @param p package
 * @return none
 */
static void check_two(const pack_t *p) {
  const pack_entry_t *a = pack_get(p, 0), *b = pack_get(p, 1);
  assert(p->count == 2 && a->size == 15 && b->size == 4);
  assert(strcmp(a->name, "items.txt") == 0 && strcmp(b->name, "raw.bin") == 0);
  assert(memcmp(pack_data(p, a), "item medkit 25\n", 15) == 0);
  assert(memcmp(pack_data(p, b), "\0\1\2\3", 4) == 0);
}

/**
 * @brief Names, sizes and bytes survive the trip through memory
 *
 * @param none
 * @return none
 */
static void test_contents(void) {
  static pack_t src, dst;
  static uint8_t buf[PACK_FILE_MAX];
  make_two(&src);
  size_t n = pack_write(&src, buf, sizeof(buf));
  assert(n == 6 + (5 + 9 + 15) + (5 + 7 + 4) && pack_read(&dst, buf, n));
  check_two(&dst);
}

/**
 * @brief Names, sizes and bytes survive the trip through a file
 *
 * @param none
 * @return none
 */
static void test_file(void) {
  static pack_t src, dst;
  make_two(&src);
  assert(pack_save(&src, TEST_PATH) && pack_load(&dst, TEST_PATH));
  check_two(&dst);
  assert(!pack_load(&dst, "build/missing.kpk") && dst.count == 0);
}

/**
 * @brief Every cut-off copy is refused and leaves an empty package
 *
 * @param none
 * @return none
 */
static void test_every_cut(void) {
  static pack_t src, dst;
  uint8_t buf[256];
  make_two(&src);
  size_t n = pack_write(&src, buf, sizeof(buf));
  for (size_t cut = 0; cut < n; ++cut)
    assert(!pack_read(&dst, buf, cut) && dst.count == 0);
}

/**
 * @brief Extra bytes after the last entry are refused
 *
 * @param none
 * @return none
 */
static void test_trailing(void) {
  static pack_t src, dst;
  uint8_t buf[256] = {0};
  make_two(&src);
  size_t n = pack_write(&src, buf, sizeof(buf));
  assert(!pack_read(&dst, buf, n + 1) && dst.count == 0);
}

int main(void) {
  test_round_trip(), test_bad_magic();
  test_small(), test_truncated();
  test_contents(), test_file();
  test_every_cut(), test_trailing();
  return 0;
}
