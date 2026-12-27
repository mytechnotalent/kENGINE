/**
 * @file targets_test.c
 * @brief Tests for the written targets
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

#include "targets.h"
#include <assert.h>
#include <stdio.h>

/**
 * @brief Whether a target is missed that should be met, or the other way round
 *
 * @param m measurements
 * @param i target index
 * @return true after printing the surprise
 */
static bool surprise(const measure_t *m, int i) {
  float v = targets_value(m, i);
  bool wrong = targets_met(i, v) == TARGETS[i].known;
  if (wrong)
    printf("surprise: %s is %.2f\n", TARGETS[i].text, v);
  return wrong;
}

/**
 * @brief Every target is met, and every known miss is still a miss
 *
 * A known miss that is met now fails, too: somebody repaired the game and has
 * to take the mark off the table.
 *
 * @param m measurements
 * @return none
 */
static void check_targets(const measure_t *m) {
  int wrong = 0;
  for (int i = 0; i < TARGET_COUNT; ++i)
    wrong += surprise(m, i);
  assert(wrong == 0);
}

/**
 * @brief The limits belong to the range
 *
 * @param none
 * @return none
 */
static void test_limits(void) {
  for (int i = 0; i < TARGET_COUNT; ++i) {
    assert(TARGETS[i].min <= TARGETS[i].max);
    assert(targets_met(i, TARGETS[i].min) && targets_met(i, TARGETS[i].max));
    assert(!targets_met(i, TARGETS[i].max + 1.0f) &&
           !targets_met(i, TARGETS[i].min - 1.0f));
  }
}

/**
 * @brief The campaigns were really played
 *
 * @param m measurements
 * @return none
 */
static void check_played(const measure_t *m) {
  for (int s = 0; s < SKILLS; ++s) {
    assert(m[s].played[0] == TARGET_RUNS && m[s].won <= TARGET_RUNS);
    for (int i = 1; i < CAMPAIGN_COUNT; ++i)
      assert(m[s].played[i] <= m[s].played[i - 1]);
    assert(m[s].tally.kills > 0 && m[s].seconds[0] > 0.0f);
  }
}

/**
 * @brief At most two targets are marked as known misses
 *
 * @param none
 * @return none
 */
static void test_known(void) {
  int known = 0;
  for (int i = 0; i < TARGET_COUNT; ++i)
    known += TARGETS[i].known;
  assert(known <= 2);
}

int main(void) {
  static measure_t m[SKILLS];
  test_limits(), test_known();
  assert(targets_measure(m));
  check_played(m), check_targets(m);
  return 0;
}
