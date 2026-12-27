/**
 * @file frametime_test.c
 * @brief Tests of the stopwatch and the frame times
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

#include "frametime.h"
#include "stopwatch.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

/**
 * @brief Whether two times are equal up to a rounding error
 *
 * @param a first time
 * @param b second time
 * @return true when they are close
 */
static int near(float a, float b) { return fabsf(a - b) < 0.001f; }

/**
 * @brief The stopwatch runs forward and measures a wait
 *
 * @param none
 * @return none
 */
static void test_watch(void) {
  double start = watch_ms(), last = start, now = start;
  for (; now - start < 5.0; now = watch_ms())
    assert(now >= last), last = now;
  assert(now - start < 5000.0);
}

/**
 * @brief 99 fast frames and one slow one: only the worst time shows it
 *
 * @param none
 * @return none
 */
static void test_hidden_jerk(void) {
  frametime_t f = {0};
  for (int i = 0; i < 100; ++i)
    frametime_add(&f, i == 40 ? 110.0f : 10.0f);
  pace_t p = frametime_pace(&f);
  assert(near(p.average, 11.0f) && near(p.slow, 10.0f));
  assert(near(p.worst, 110.0f));
}

/**
 * @brief Two slow frames in a hundred move the slow time
 *
 * @param none
 * @return none
 */
static void test_slow(void) {
  float ms[100];
  for (int i = 0; i < 100; ++i)
    ms[i] = i < 2 ? 50.0f : 10.0f;
  pace_t p = pace_of(ms, 100);
  assert(near(p.average, 10.8f) && near(p.slow, 50.0f));
}

/**
 * @brief Old frames are forgotten, and nothing is read before it was stored
 *
 * @param none
 * @return none
 */
static void test_ring(void) {
  frametime_t f = {0};
  assert(frametime_pace(&f).average == 0.0f);
  frametime_add(&f, 1000.0f), assert(near(frametime_pace(&f).worst, 1000.0f));
  for (int i = 0; i < FRAMES_KEPT; ++i)
    frametime_add(&f, 16.0f);
  assert(f.count == FRAMES_KEPT && near(frametime_pace(&f).worst, 16.0f));
}

/**
 * @brief Judging the frames leaves them in their order
 *
 * @param none
 * @return none
 */
static void test_untouched(void) {
  frametime_t f = {0};
  frametime_add(&f, 30.0f), frametime_add(&f, 20.0f);
  assert(near(frametime_pace(&f).average, 25.0f));
  assert(f.ms[0] == 30.0f && f.ms[1] == 20.0f);
}

/**
 * @brief The rate belongs to the average time, not to the average rate
 *
 * @param none
 * @return none
 */
static void test_rate(void) {
  float ms[2] = {10.0f, 40.0f};
  pace_t p = pace_of(ms, 2);
  assert(near(pace_rate(p.average), 40.0f));
  assert(near((pace_rate(10.0f) + pace_rate(40.0f)) / 2.0f, 62.5f));
  assert(near(pace_rate(16.0f), 62.5f) && pace_rate(0.0f) == 0.0f);
}

int main(void) {
  test_watch(), test_hidden_jerk(), test_slow();
  test_ring(), test_untouched(), test_rate();
  puts("frame time: every test passed");
  return 0;
}
