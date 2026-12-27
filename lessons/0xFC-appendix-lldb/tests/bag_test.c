/**
 * @file bag_test.c
 * @brief Tests the bag at and beyond its limit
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

#include "bag.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief The fifth item is refused and the health stays
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  bag_t b;
  bag_init(&b, 100);
  for (int item = 1; item <= BAG_SIZE; ++item)
    assert(bag_add(&b, item) && b.items[item - 1] == item);
  assert(!bag_add(&b, 5) && b.count == BAG_SIZE && b.hp == 100);
}

/**
 * @brief The label tells how full the bag is
 *
 * @param none
 * @return none
 */
static void test_label(void) {
  bag_t b;
  bag_init(&b, 1), bag_add(&b, 7);
  char *label = bag_label(&b);
  assert(label != NULL && strcmp(label, "1 of 4") == 0);
  free(label);
}

int main(void) {
  test_full();
  test_label();
  printf("bag: full, label: ok\n");
  return 0;
}
