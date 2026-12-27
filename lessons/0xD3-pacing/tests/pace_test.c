/**
 * @file pace_test.c
 * @brief Tests for the timelines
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

#include "pace.h"
#include <assert.h>
#include <math.h>
#include <string.h>

// Two campaigns, to compare them.
static pace_t a[CAMPAIGN_COUNT], b[CAMPAIGN_COUNT];

/**
 * @brief The three moods fill the whole level
 *
 * @param p timeline
 * @return none
 */
static void check_sums(const pace_t *p) {
  float sum = 0.0f;
  for (int m = 0; m < PACE_COUNT; ++m)
    sum += p->seconds[m];
  assert(p->done && fabsf(sum - p->total) < 0.1f);
}

/**
 * @brief The longest quiet time fits into the level and into its quiet moods
 *
 * @param p timeline
 * @return none
 */
static void check_quiet(const pace_t *p) {
  assert(p->quiet > 0.0f && p->quiet_at >= 0.0f && p->quiet < 30.0f);
  assert(p->quiet_at + p->quiet <= p->total + 0.1f);
  assert(p->quiet <= p->seconds[PACE_WALK] + p->seconds[PACE_LOOK] + 0.1f);
}

/**
 * @brief Both rows have one sign for every two seconds
 *
 * @param p timeline
 * @return none
 */
static void check_rows(const pace_t *p) {
  assert(p->slices == (int)(p->total / PACE_SLICE + 0.001f));
  assert((int)strlen(p->mood) == p->slices);
  assert((int)strlen(p->health) == p->slices);
  assert((int)strspn(p->mood, "Fwl") == p->slices);
  assert((int)strspn(p->health, "0123456789") == p->slices);
  assert(strchr(p->mood, 'F') != NULL && strchr(p->mood, 'w') != NULL);
}

/**
 * @brief The digits never lie below the lowest health
 *
 * @param p timeline
 * @return none
 */
static void check_low(const pace_t *p) {
  assert(p->low > 0.0f && p->low <= 100.0f);
  for (int i = 0; i < p->slices; ++i)
    assert(p->health[i] - '0' >= (int)(p->low / 10.0f) || p->low > 90.0f);
}

/**
 * @brief The par leaves a person 1.5 to 2.5 times the time of the bot
 *
 * @param none
 * @return none
 */
static void test_par(void) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    float ratio = (float)CAMPAIGN[i].par / a[i].total;
    assert(ratio > 1.5f && ratio < 2.5f);
  }
}

/**
 * @brief Two campaigns from the same start are equal
 *
 * @param none
 * @return none
 */
static void test_repeat(void) {
  assert(pace_campaign(1, b));
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    assert(strcmp(a[i].mood, b[i].mood) == 0 && a[i].total == b[i].total);
}

int main(void) {
  assert(pace_campaign(1, a));
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    check_sums(&a[i]), check_quiet(&a[i]), check_rows(&a[i]), check_low(&a[i]);
  test_par(), test_repeat();
  return 0;
}
