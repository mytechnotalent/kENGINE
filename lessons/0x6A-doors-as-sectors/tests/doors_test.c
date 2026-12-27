/**
 * @file doors_test.c
 * @brief Tests for the door sector manager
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "doors.h"
#include <assert.h>

// Player height used in the passability tests.
#define BODY 1.8f

/**
 * @brief A new set is empty and doors are added up to capacity
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  doors_t d;
  doors_init(&d);
  for (int i = 0; i < DOOR_MAX; ++i)
    assert(doors_add(&d, i, 0.0f, 0.0f, 3.0f));
  assert(!doors_add(&d, 9, 0.0f, 0.0f, 3.0f));
}

/**
 * @brief A closed door refuses a body and blocks nothing else
 *
 * @param none
 * @return none
 */
static void test_closed(void) {
  doors_t d;
  doors_init(&d);
  doors_add(&d, 2, 0.0f, 0.0f, 3.0f);
  assert(!doors_passable(&d, 2, BODY));
  assert(doors_passable(&d, 5, BODY));
  assert(doors_ceil(&d, 2, -1.0f) == 0.0f && doors_ceil(&d, 5, -1.0f) == -1.0f);
}

/**
 * @brief A door at a column with its ceiling height
 *
 * @param d doors
 * @param x column
 * @param top ceiling
 * @return none
 */
static void one_door(doors_t *d, int x, float top) {
  doors_init(d);
  doors_add(d, x, 0.0f, 0.0f, top);
  doors_trigger(d, x);
}

/**
 * @brief Triggering raises the ceiling and reports movement
 *
 * @param none
 * @return none
 */
static void test_open(void) {
  doors_t d;
  one_door(&d, 1, 3.0f);
  bool moved = false;
  for (int i = 0; i < 200 && !doors_passable(&d, 1, BODY); ++i)
    moved |= doors_update(&d, 0.02f);
  assert(moved && doors_passable(&d, 1, BODY));
}

/**
 * @brief A settled door reports no movement
 *
 * @param none
 * @return none
 */
static void test_settle(void) {
  doors_t d;
  one_door(&d, 1, 3.0f);
  for (int i = 0; i < 400; ++i)
    doors_update(&d, 0.02f);
  assert(!doors_update(&d, 0.02f));
}

/**
 * @brief A low opening stays impassable however long it opens
 *
 * @param none
 * @return none
 */
static void test_low(void) {
  doors_t d;
  one_door(&d, 3, 1.2f);
  for (int i = 0; i < 400; ++i)
    doors_update(&d, 0.02f);
  assert(!doors_passable(&d, 3, BODY));
}

/**
 * @brief Triggering an unknown column does nothing
 *
 * @param none
 * @return none
 */
static void test_unknown(void) {
  doors_t d;
  doors_init(&d);
  doors_trigger(&d, 42);
  assert(!doors_update(&d, 0.1f));
}

int main(void) {
  test_add(), test_closed();
  test_open(), test_settle();
  test_low(), test_unknown();
  return 0;
}
