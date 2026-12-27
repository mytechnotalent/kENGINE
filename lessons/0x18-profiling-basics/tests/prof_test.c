/**
 * @file prof_test.c
 * @brief Tests for the rolling timing samples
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

#include "prof.h"
#include <assert.h>

/**
 * @brief A new timer is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  prof_t p;
  prof_init(&p);
  assert(p.count == 0);
  assert(prof_avg(&p) == 0.0f && prof_max(&p) == 0.0f && prof_min(&p) == 0.0f);
}

/**
 * @brief One sample is its own average, min and max
 *
 * @param none
 * @return none
 */
static void test_one(void) {
  prof_t p;
  prof_init(&p);
  prof_add(&p, 5.0f);
  assert(p.count == 1);
  assert(prof_avg(&p) == 5.0f && prof_min(&p) == 5.0f && prof_max(&p) == 5.0f);
}

/**
 * @brief Several samples aggregate correctly
 *
 * @param none
 * @return none
 */
static void test_stats(void) {
  prof_t p;
  prof_init(&p);
  prof_add(&p, 1.0f), prof_add(&p, 2.0f), prof_add(&p, 3.0f);
  assert(prof_avg(&p) == 2.0f);
  assert(prof_min(&p) == 1.0f && prof_max(&p) == 3.0f);
}

/**
 * @brief The ring keeps only the newest samples
 *
 * @param none
 * @return none
 */
static void test_ring(void) {
  prof_t p = {0};
  for (int i = 1; i <= PROF_SAMPLES + 10; ++i)
    prof_add(&p, (float)i);
  assert(p.count == PROF_SAMPLES);
  assert(prof_max(&p) == (float)(PROF_SAMPLES + 10));
  assert(prof_min(&p) == 11.0f);
}

/**
 * @brief Over-budget samples are counted
 *
 * @param none
 * @return none
 */
static void test_over(void) {
  prof_t p;
  prof_init(&p);
  prof_add(&p, 5.0f), prof_add(&p, 15.0f), prof_add(&p, 25.0f);
  assert(prof_over(&p, 10.0f) == 2);
}

int main(void) {
  test_init(), test_one(), test_stats();
  test_ring(), test_over();
  return 0;
}
