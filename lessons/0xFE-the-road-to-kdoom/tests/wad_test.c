/**
 * @file wad_test.c
 * @brief Tests the WAD writer, the reader and fixed point
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#include "fixed.h"
#include "tiny.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// The file every test starts with.
static wad_t wad;

/**
 * @brief Numbers keep their sign and stand with the lowest byte first
 *
 * @param none
 * @return none
 */
static void test_numbers(void) {
  uint8_t b[4];
  wad_put(b, 3001, 2), assert(b[0] == 0xB9 && b[1] == 0x0B);
  assert(wad_get(b, 2) == 3001);
  wad_put(b, -64, 2), assert(wad_get(b, 2) == -64);
  wad_put(b, -2, 4), assert(wad_get(b, 4) == -2 && b[3] == 0xFF);
}

/**
 * @brief Every offset of the tiny file is the one worked out in the chapter
 *
 * @param none
 * @return none
 */
static void test_layout(void) {
  assert(tiny_build(&wad) && wad.size == 80 && wad_count(&wad) == 2);
  assert(memcmp(wad.bytes, "PWAD\2\0\0\0\x30\0\0\0", 12) == 0);
  assert(memcmp(wad.bytes + 72, "VERTEXES", 8) == 0);
  lump_t l;
  assert(wad_lump(&wad, 1, &l) && l.data == wad.bytes + 32 && l.size == 16);
  assert(strcmp(l.name, "VERTEXES") == 0 && !wad_lump(&wad, 2, &l));
}

/**
 * @brief The last of two lumps with one name wins
 *
 * @param none
 * @return none
 */
static void test_find(void) {
  static wad_t w;
  const uint8_t data[2] = {1, 2};
  const lump_t l[] = {{"A", data, 1}, {"B", data, 0}, {"A", data + 1, 1}};
  assert(wad_build(&w, l, 3) && wad_find(&w, "A") == 2);
  assert(wad_find(&w, "B") == 1 && wad_find(&w, "C") == -1);
}

/**
 * @brief Damaged files are refused and never read beyond their end
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  lump_t l = {"BIG", wad.bytes, WAD_MAX};
  assert(!wad_build(&wad, &l, 1));
  tiny_build(&wad), wad.size = 79, assert(wad_count(&wad) == -1);
  tiny_build(&wad), wad.bytes[0] = 'Q', assert(wad_count(&wad) == -1);
  tiny_build(&wad), wad_put(wad.bytes + 4, -1, 4), assert(wad_count(&wad) < 0);
}

/**
 * @brief A lump that points behind the end is refused, the next one is fine
 *
 * @param none
 * @return none
 */
static void test_bad_entry(void) {
  lump_t l;
  tiny_build(&wad), wad_put(wad.bytes + 52, 81, 4);
  assert(!wad_lump(&wad, 0, &l) && wad_lump(&wad, 1, &l));
}

/**
 * @brief Fixed point agrees with the numbers of the chapter
 *
 * @param none
 * @return none
 */
static void test_fixed(void) {
  assert(fixed_from(1.0) == FRAC_UNIT && fixed_from(20.5) == 1343488);
  assert(fixed_to(1343488) == 20.5 && fixed_to(fixed_from(-0.25)) == -0.25);
  assert(fixed_mul(fixed_from(20.5), fixed_from(2.0)) == fixed_from(41.0));
  assert(fixed_mul(fixed_from(-1.5), fixed_from(0.5)) == fixed_from(-0.75));
}

int main(void) {
  test_numbers(), test_layout(), test_find(), test_damage();
  test_bad_entry(), test_fixed();
  assert(tiny_run("build/tiny.wad") == 0);
  assert(tiny_run("build/none/tiny.wad") == 1);
  printf("wad: numbers, layout, find, damage, fixed: ok\n");
  return 0;
}
