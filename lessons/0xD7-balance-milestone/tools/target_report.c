/**
 * @file target_report.c
 * @brief Print every target with its measured value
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
#include <stdio.h>

/**
 * @brief Print one target, its range, its value and the verdict
 *
 * @param m measurements
 * @param i target index
 * @return true when the result is the expected one
 */
static bool print_target(const measure_t *m, int i) {
  const target_t *t = &TARGETS[i];
  float v = targets_value(m, i);
  bool met = targets_met(i, v);
  printf("%-38s%7.1f%7.1f%8.2f  %s\n", t->text, t->min, t->max, v,
         met ? "ok" : (t->known ? "MISS, known" : "MISS, NEW"));
  return met != t->known;
}

/**
 * @brief Print the averages per level on one difficulty
 *
 * @param m measurements
 * @return none
 */
static void print_levels(const measure_t *m) {
  for (int i = 0; i < CAMPAIGN_COUNT; ++i) {
    float n = m->played[i] > 0 ? (float)m->played[i] : 1.0f;
    printf("%6.0f/%-3.0f", m->seconds[i] / n, m->health[i] / n);
  }
  printf("\n");
}

/**
 * @brief Print all targets
 *
 * @param m measurements
 * @return number of targets with the expected result
 */
static int print_targets(const measure_t *m) {
  int expected = 0;
  printf("\n%-38s%7s%7s%8s\n", "target", "min", "max", "value");
  for (int i = 0; i < TARGET_COUNT; ++i)
    expected += print_target(m, i);
  printf("%d of %d as expected\n", expected, TARGET_COUNT);
  return expected;
}

int main(void) {
  static measure_t m[SKILLS];
  if (!targets_measure(m))
    return 1;
  printf("Seconds / health lost per level, easy, normal, hard\n");
  print_levels(&m[0]), print_levels(&m[1]), print_levels(&m[2]);
  return print_targets(m) == TARGET_COUNT ? 0 : 1;
}
