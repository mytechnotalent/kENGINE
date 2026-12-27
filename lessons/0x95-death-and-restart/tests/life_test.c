/**
 * @file life_test.c
 * @brief Tests for death and restart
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

#include "life.h"
#include <assert.h>

/**
 * @brief Init clamps and sets game over at zero
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  life_t l;
  life_init(&l, 5);
  assert(life_count(&l) == 5 && !life_over(&l));
}

/**
 * @brief Init clamps and sets game over at zero
 *
 * @param none
 * @return none
 */
static void test_init_clamps(void) {
  life_t l;
  life_init(&l, 0);
  assert(life_count(&l) == 0 && life_over(&l));
  life_init(&l, 99);
  assert(life_count(&l) == LIVES_MAX);
}

/**
 * @brief A negative count becomes zero lives, not minus four
 *
 * @param none
 * @return none
 */
static void test_init_negative(void) {
  life_t l;
  life_init(&l, -4);
  assert(life_count(&l) == 0 && life_over(&l));
}

/**
 * @brief Losing a life counts down
 *
 * @param none
 * @return none
 */
static void test_lose(void) {
  life_t l;
  life_init(&l, 3);
  assert(life_lose(&l) && life_count(&l) == 2);
  assert(!life_over(&l));
}

/**
 * @brief Losing the last life ends the game
 *
 * @param none
 * @return none
 */
static void test_gameover(void) {
  life_t l;
  life_init(&l, 1);
  assert(life_lose(&l));
  assert(life_over(&l) && life_count(&l) == 0);
}

/**
 * @brief Losing at game over is refused
 *
 * @param none
 * @return none
 */
static void test_lose_over(void) {
  life_t l;
  life_init(&l, 0);
  assert(!life_lose(&l));
  assert(life_count(&l) == 0);
}

/**
 * @brief Reset restores the starting lives
 *
 * @param none
 * @return none
 */
static void test_reset(void) {
  life_t l;
  life_init(&l, 3);
  life_lose(&l), life_lose(&l), life_lose(&l);
  life_reset(&l, 5);
  assert(life_count(&l) == 5 && !life_over(&l));
}

int main(void) {
  test_init_negative();
  test_init(), test_init_clamps(), test_lose();
  test_gameover(), test_lose_over();
  test_reset();
  return 0;
}
