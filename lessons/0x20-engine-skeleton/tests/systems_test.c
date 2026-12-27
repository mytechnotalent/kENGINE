/**
 * @file systems_test.c
 * @brief Tests for the ordered system list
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

#include "systems.h"
#include <assert.h>
#include <stddef.h>

// Recorded callback order.
static char calls[16];
// Number of recorded calls.
static int n;
// Unique names for the capacity test.
static const char *NAMES[] = {"a", "b", "c", "d", "e", "f", "g", "h"};

/**
 * @brief Record an a call
 *
 * @param dt unused
 * @return none
 */
static void rec_a(float dt) { (void)dt, calls[n++] = 'a'; }

/**
 * @brief Record a b call
 *
 * @param dt unused
 * @return none
 */
static void rec_b(float dt) { (void)dt, calls[n++] = 'b'; }

/**
 * @brief Record a draw call
 *
 * @param none
 * @return none
 */
static void rec_draw(void) { calls[n++] = 'D'; }

/**
 * @brief Reset the recorder
 *
 * @param none
 * @return none
 */
static void clear_calls(void) { n = 0; }

/**
 * @brief Register the a and b update systems
 *
 * @param s systems
 * @return none
 */
static void add_pair(systems_t *s) {
  systems_add(s, &(system_t){"a", rec_a, NULL, true});
  systems_add(s, &(system_t){"b", rec_b, NULL, true});
}

/**
 * @brief A new list is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  systems_t s;
  systems_init(&s);
  assert(systems_count(&s) == 0);
  assert(systems_find(&s, "a") == -1);
}

/**
 * @brief A system is added and found by name
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  systems_t s;
  systems_init(&s);
  assert(systems_add(&s, &(system_t){"a", rec_a, NULL, true}));
  assert(systems_count(&s) == 1);
  assert(systems_find(&s, "a") == 0);
}

/**
 * @brief A duplicate name is refused
 *
 * @param none
 * @return none
 */
static void test_duplicate(void) {
  systems_t s;
  systems_init(&s);
  assert(systems_add(&s, &(system_t){"a", rec_a, NULL, true}));
  assert(!systems_add(&s, &(system_t){"a", rec_b, NULL, true}));
}

/**
 * @brief The list stops at its capacity
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  systems_t s;
  systems_init(&s);
  for (int i = 0; i < SYSTEMS_MAX; ++i)
    assert(systems_add(&s, &(system_t){NAMES[i], rec_a, NULL, true}));
  assert(!systems_add(&s, &(system_t){"extra", rec_a, NULL, true}));
}

/**
 * @brief Updates run in insertion order
 *
 * @param none
 * @return none
 */
static void test_order(void) {
  systems_t s;
  systems_init(&s);
  add_pair(&s);
  clear_calls();
  systems_update(&s, 0.016f);
  assert(n == 2 && calls[0] == 'a' && calls[1] == 'b');
}

/**
 * @brief Draw callbacks run too
 *
 * @param none
 * @return none
 */
static void test_draw(void) {
  systems_t s;
  systems_init(&s);
  systems_add(&s, &(system_t){"d", NULL, rec_draw, true});
  clear_calls();
  systems_draw(&s);
  assert(n == 1 && calls[0] == 'D');
}

/**
 * @brief Inactive systems are skipped
 *
 * @param none
 * @return none
 */
static void test_inactive(void) {
  systems_t s;
  systems_init(&s);
  add_pair(&s);
  assert(systems_set_active(&s, "a", false));
  clear_calls(), systems_update(&s, 0.016f);
  assert(n == 1 && calls[0] == 'b');
}

/**
 * @brief Setting a missing system is refused
 *
 * @param none
 * @return none
 */
static void test_set_missing(void) {
  systems_t s;
  systems_init(&s);
  assert(!systems_set_active(&s, "missing", false));
}

int main(void) {
  test_init(), test_add(), test_duplicate(), test_full();
  test_order(), test_draw(), test_inactive(), test_set_missing();
  return 0;
}
