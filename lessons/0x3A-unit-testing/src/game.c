/**
 * @file game.c
 * @brief The demo suite for the stats module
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

#include "game.h"
#include "stats.h"
#include "testkit.h"

/**
 * @brief Check the average
 *
 * @param none
 * @return none
 */
static void test_avg(void) {
  float v[] = {1, 2, 3, 4};
  tk_check(stats_avg(v, 4) == 2.5f, "average of 1..4");
  tk_check(stats_avg(v, 0) == 0.0f, "empty average is zero");
}

/**
 * @brief Check the minimum and maximum
 *
 * @param none
 * @return none
 */
static void test_minmax(void) {
  float v[] = {3, -1, 7};
  tk_check(stats_min(v, 3) == -1.0f, "min");
  tk_check(stats_max(v, 3) == 7.0f, "max");
}

/**
 * @brief Check the clamp
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  tk_check(stats_clamp(5, 0, 3) == 3.0f, "clamp high");
  tk_check(stats_clamp(-5, 0, 3) == 0.0f, "clamp low");
}

int game_run(void) {
  tk_t suite;
  tk_init(&suite);
  tk_add(&suite, "average", test_avg);
  tk_add(&suite, "min max", test_minmax);
  tk_add(&suite, "clamp", test_clamp);
  return tk_run(&suite);
}
