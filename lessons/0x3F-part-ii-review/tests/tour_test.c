/**
 * @file tour_test.c
 * @brief Tests for the mode switcher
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

#include "tour.h"
#include <assert.h>
#include <string.h>

/**
 * @brief The tour starts on the first panel
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  tour_t t;
  tour_init(&t);
  assert(t.mode == 0 && strcmp(tour_name(&t), "shapes") == 0);
}

/**
 * @brief Next wraps from the last panel to the first
 *
 * @param none
 * @return none
 */
static void test_next(void) {
  tour_t t;
  tour_init(&t);
  for (int i = 1; i <= TOUR_MODES; ++i) {
    tour_next(&t);
    assert(t.mode == i % TOUR_MODES);
  }
}

/**
 * @brief Previous wraps from the first panel to the last
 *
 * @param none
 * @return none
 */
static void test_prev(void) {
  tour_t t;
  tour_init(&t);
  tour_prev(&t);
  assert(t.mode == TOUR_MODES - 1);
}

/**
 * @brief Every mode has a name
 *
 * @param none
 * @return none
 */
static void test_names_valid(void) {
  tour_t t;
  tour_init(&t);
  for (int i = 0; i < TOUR_MODES; ++i) {
    t.mode = i;
    assert(strcmp(tour_name(&t), "?") != 0);
  }
}

/**
 * @brief Out-of-range modes are safe
 *
 * @param none
 * @return none
 */
static void test_names_range(void) {
  tour_t t;
  tour_init(&t);
  t.mode = 99;
  assert(strcmp(tour_name(&t), "?") == 0);
}

int main(void) {
  test_init(), test_next();
  test_prev(), test_names_valid(), test_names_range();
  return 0;
}
