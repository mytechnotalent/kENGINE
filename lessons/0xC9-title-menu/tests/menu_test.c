/**
 * @file menu_test.c
 * @brief Tests for moving through a menu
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

#include "menu.h"
#include <assert.h>
#include <stdio.h>

/**
 * @brief One step down and up in a menu of five rows
 *
 * @param none
 * @return none
 */
static void test_step(void) {
  assert(menu_move(1, 5, 1) == 2);
  assert(menu_move(2, 5, -1) == 1);
  assert(menu_move(3, 5, 0) == 3);
}

/**
 * @brief The last row leads to the first and the first to the last
 *
 * @param none
 * @return none
 */
static void test_wrap(void) {
  assert(menu_move(4, 5, 1) == 0);
  assert(menu_move(0, 5, -1) == 4);
  assert(menu_move(1, 2, 1) == 0);
  assert(menu_move(0, 2, -1) == 1);
}

/**
 * @brief A menu with one row stays there, one without rows gives row 0
 *
 * @param none
 * @return none
 */
static void test_small(void) {
  assert(menu_move(0, 1, 1) == 0 && menu_move(0, 1, -1) == 0);
  assert(menu_move(0, 0, 1) == 0 && menu_move(3, 0, -1) == 0);
}

/**
 * @brief Walk once around a menu and see every row exactly once
 *
 * @param count number of rows
 * @param step 1 or -1
 * @return none
 */
static void check_round(int count, int step) {
  int pick = 0, seen = 0;
  for (int i = 0; i < count; ++i) {
    seen |= 1 << pick, pick = menu_move(pick, count, step);
    assert(pick >= 0 && pick < count);
  }
  assert(pick == 0 && seen == (1 << count) - 1);
}

int main(void) {
  test_step(), test_wrap(), test_small();
  for (int count = 1; count <= 10; ++count)
    check_round(count, 1), check_round(count, -1);
  printf("menu: every row reached, both ways, for 1 to 10 rows: ok\n");
  return 0;
}
