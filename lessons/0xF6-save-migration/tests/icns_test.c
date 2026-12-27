/**
 * @file icns_test.c
 * @brief Tests for the icon reader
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

#include "icns.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Types in the test file, the last one is no picture.
#define TYPES 11
// Bytes of one entry in the test file: 8 in front and 4 of content.
#define ENTRY 12
// Bytes of the whole test file.
#define SIZE (8 + TYPES * ENTRY)

static const char *const TYPE[TYPES] = {"ic04", "ic05", "ic07", "ic08",
                                        "ic09", "ic10", "ic11", "ic12",
                                        "ic13", "ic14", "info"};
// The test file, and what was read from it.
static unsigned char bytes[SIZE];
static icon_t icons[ICNS_MAX];

/**
 * @brief Write four letters and a small number
 *
 * @param at place in the file
 * @param name four letters
 * @param size number below 256
 * @return none
 */
static void put(int at, const char *name, int size) {
  memcpy(bytes + at, name, 4);
  bytes[at + 7] = (unsigned char)size;
}

/**
 * @brief Make a correct file with eleven small entries
 *
 * @param none
 * @return none
 */
static void make(void) {
  memset(bytes, 0, SIZE);
  put(0, "icns", SIZE);
  for (int i = 0; i < TYPES; ++i)
    put(8 + i * ENTRY, TYPE[i], ENTRY);
}

/**
 * @brief Read the test file
 *
 * @param none
 * @return number of pictures, -1 for a damaged file
 */
static int read_all(void) { return icns_read(bytes, SIZE, icons, ICNS_MAX); }

/**
 * @brief Every picture is listed, and the entry "info" is not
 *
 * @param none
 * @return none
 */
static void test_good(void) {
  make(), assert(read_all() == 10);
  assert(strcmp(icons[0].type, "ic04") == 0 && icons[0].pixels == 16);
  assert(icons[5].pixels == 1024 && icons[5].bytes == ENTRY);
  assert(icns_complete(icons, 10) && icns_pixels("info") == 0);
}

/**
 * @brief A missing size is noticed, a missing double is not a problem
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  make(), put(8 + 7 * ENTRY, "none", ENTRY);
  assert(read_all() == 9 && !icns_complete(icons, 9));
  make(), put(8 + 6 * ENTRY, "none", ENTRY);
  assert(read_all() == 9 && icns_complete(icons, 9));
  assert(!icns_complete(icons, 0) && !icns_complete(icons, -1));
}

/**
 * @brief Wrong letters, wrong sizes and cut files are refused
 *
 * @param none
 * @return none
 */
static void test_damaged(void) {
  make(), bytes[0] = 'x', assert(read_all() == -1);
  make(), bytes[7] = SIZE - 1, assert(read_all() == -1);
  make(), bytes[8 + 7] = 0, assert(read_all() == -1);
  make(), bytes[8 + 7] = 255, assert(read_all() == -1);
  for (size_t n = 0; n < SIZE; ++n)
    make(), assert(icns_read(bytes, n, icons, ICNS_MAX) == -1);
}

/**
 * @brief The list is never filled past its end
 *
 * @param none
 * @return none
 */
static void test_room(void) {
  make(), strcpy(icons[3].type, "end");
  assert(icns_read(bytes, SIZE, icons, 3) == 3);
  assert(strcmp(icons[3].type, "end") == 0);
}

int main(void) {
  test_good(), test_missing(), test_damaged(), test_room();
  puts("icns: seven sizes, and damaged files are refused");
  return 0;
}
