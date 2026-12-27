/**
 * @file reload_test.c
 * @brief Tests for content hot reload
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

#include "content.h"
#include "reload.h"
#include <assert.h>

/**
 * @brief First apply loads content
 *
 * @param none
 * @return none
 */
static void test_first(void) {
  content_table_t t;
  reload_state_t r;
  reload_init(&r);
  assert(reload_apply(&r, &t, "item potion 25\n", 1));
  assert(r.loaded == 1 && r.reloads == 1);
}

/**
 * @brief Same version does not reload
 *
 * @param none
 * @return none
 */
static void test_same_version(void) {
  content_table_t t;
  reload_state_t r;
  reload_init(&r);
  reload_apply(&r, &t, "item potion 25\n", 1);
  assert(!reload_apply(&r, &t, "item potion 25\n", 1));
  assert(r.reloads == 1);
}

/**
 * @brief New version swaps table
 *
 * @param none
 * @return none
 */
static void test_swap(void) {
  content_table_t t;
  reload_state_t r;
  reload_init(&r);
  reload_apply(&r, &t, "item potion 25\n", 1);
  assert(reload_apply(&r, &t, "item potion 25\nenemy slime 10\n", 2));
  assert(t.count == 2 && r.version == 2);
}

/**
 * @brief Bad text keeps old table
 *
 * @param none
 * @return none
 */
static void test_bad(void) {
  content_table_t t;
  reload_state_t r;
  reload_init(&r);
  reload_apply(&r, &t, "item potion 25\n", 1);
  assert(!reload_apply(&r, &t, "bad line\n", 2));
  assert(t.count == 1 && r.version == 1);
}

/**
 * @brief A typing mistake keeps the old table and names the line
 *
 * @param none
 * @return none
 */
static void test_typo(void) {
  content_table_t t;
  reload_state_t r;
  reload_init(&r);
  reload_apply(&r, &t, "item medkit 25\n", 1);
  assert(!reload_apply(&r, &t, "item medkit 25\nenmy imp 30\n", 2));
  assert(t.count == 1 && r.loaded == 1 && r.bad_line == 2);
}

/**
 * @brief A duplicate name keeps the old table
 *
 * @param none
 * @return none
 */
static void test_duplicate(void) {
  content_table_t t;
  reload_state_t r;
  reload_init(&r);
  reload_apply(&r, &t, "item medkit 25\n", 1);
  assert(!reload_apply(&r, &t, "item armor 5\nitem armor 5\n", 2));
  assert(content_find(&t, "medkit") == 0 && r.version == 1);
}

/**
 * @brief A bad version is tried once, a repaired version is accepted
 *
 * @param none
 * @return none
 */
static void test_seen(void) {
  content_table_t t;
  reload_state_t r;
  reload_init(&r);
  assert(!reload_apply(&r, &t, "oops\n", 7) && r.seen == 7);
  assert(!reload_apply(&r, &t, "item medkit 25\n", 7));
  assert(reload_apply(&r, &t, "item medkit 25\n", 8));
}

/**
 * @brief A new time or a new size gives a new stamp, and a stamp is never 0
 *
 * @param none
 * @return none
 */
static void test_stamp(void) {
  assert(reload_stamp(1000, 50) != reload_stamp(1001, 50));
  assert(reload_stamp(1000, 50) != reload_stamp(1000, 51));
  assert(reload_stamp(0, 0) != 0);
}

int main(void) {
  test_first(), test_same_version();
  test_swap(), test_bad();
  test_typo(), test_duplicate();
  test_seen(), test_stamp();
  return 0;
}
