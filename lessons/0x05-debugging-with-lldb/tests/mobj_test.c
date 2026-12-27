/**
 * @file mobj_test.c
 * @brief Tests for monster lookup and damage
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

#include "debug.h"
#include <assert.h>
#include <stddef.h>

/**
 * @brief A known id returns its monster
 *
 * @param none
 * @return none
 */
static void test_find(void) {
  mobj_t *m = mobj_find(2);
  assert(m != NULL);
  assert(m->id == 2);
  assert(m->hp == 50);
}

/**
 * @brief An unknown id returns NULL
 *
 * @param none
 * @return none
 */
static void test_find_missing(void) {
  assert(mobj_find(99) == NULL);
  assert(mobj_find(-1) == NULL);
}

/**
 * @brief Damage subtracts from the current health
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  int before = mobj_find(1)->hp;
  assert(mobj_damage(1, 30));
  assert(mobj_find(1)->hp == before - 30);
}

/**
 * @brief Damaging an unknown id reports failure and does not crash
 *
 * @param none
 * @return none
 */
static void test_damage_missing(void) { assert(!mobj_damage(99, 10)); }

int main(void) {
  test_find();
  test_find_missing();
  test_damage();
  test_damage_missing();
  return 0;
}
