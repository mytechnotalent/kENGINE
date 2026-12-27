/**
 * @file ticker_test.c
 * @brief Tests for the fixed-step accumulator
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

#include "ticker.h"
#include <assert.h>

/**
 * @brief One exact step consumes the accumulator
 *
 * @param none
 * @return none
 */
static void test_one_step(void) {
  ticker_t t;
  ticker_init(&t, 0.25f);
  assert(ticker_update(&t, 0.25f, 10) == 1);
  assert(t.ticks == 1);
  assert(ticker_alpha(&t) == 0.0f);
}

/**
 * @brief Half a step does nothing until the other half arrives
 *
 * @param none
 * @return none
 */
static void test_accumulate(void) {
  ticker_t t;
  ticker_init(&t, 0.25f);
  assert(ticker_update(&t, 0.125f, 10) == 0);
  assert(ticker_alpha(&t) == 0.5f);
  assert(ticker_update(&t, 0.125f, 10) == 1);
  assert(t.ticks == 1);
}

/**
 * @brief A long frame runs several steps
 *
 * @param none
 * @return none
 */
static void test_catch_up(void) {
  ticker_t t;
  ticker_init(&t, 0.25f);
  assert(ticker_update(&t, 0.6f, 10) == 2);
  assert(t.ticks == 2);
}

/**
 * @brief The safety limit caps the work and drops the rest
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  ticker_t t;
  ticker_init(&t, 0.25f);
  assert(ticker_update(&t, 10.0f, 5) == 5);
  assert(t.ticks == 5);
  assert(t.accumulator == 0.0f);
}

/**
 * @brief Hitting the limit exactly keeps the leftover fraction
 *
 * @param none
 * @return none
 */
static void test_limit_leftover(void) {
  ticker_t t;
  ticker_init(&t, 0.25f);
  assert(ticker_update(&t, 1.375f, 5) == 5);
  assert(ticker_alpha(&t) == 0.5f);
}

/**
 * @brief A fresh ticker with the test step
 *
 * @param none
 * @return initialized ticker
 */
static ticker_t new_ticker(void) {
  ticker_t t;
  ticker_init(&t, 0.015625f);
  return t;
}

/**
 * @brief Feed the same total time in equal slices
 *
 * @param t ticker
 * @param frame_dt slice length
 * @param frames number of slices
 * @return none
 */
static void feed(ticker_t *t, float frame_dt, int frames) {
  for (int i = 0; i < frames; ++i)
    ticker_update(t, frame_dt, 100);
}

/**
 * @brief Equal total time gives equal ticks at any frame rate
 *
 * @param none
 * @return none
 */
static void test_deterministic(void) {
  ticker_t a = new_ticker(), b = new_ticker(), c = new_ticker();
  feed(&a, 0.25f, 4);
  feed(&b, 0.5f, 2);
  feed(&c, 1.0f, 1);
  assert(a.ticks == 64 && b.ticks == 64 && c.ticks == 64);
}

int main(void) {
  test_one_step(), test_accumulate(), test_catch_up();
  test_clamp(), test_limit_leftover(), test_deterministic();
  return 0;
}
