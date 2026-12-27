/**
 * @file pacing_report.c
 * @brief Print the timeline of every level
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
#include <stdio.h>

/**
 * @brief Print the numbers of one level
 *
 * @param i level number from 0
 * @param p timeline
 * @return none
 */
static void print_numbers(int i, const pace_t *p) {
  float par = (float)CAMPAIGN[i].par;
  printf("%5d%7.0f%6.0f%6.0f%7.0f%5.0f%7.2f%7.1f%5.0f%8.0f\n", i + 1,
         p->seconds[PACE_FIGHT], p->seconds[PACE_WALK], p->seconds[PACE_LOOK],
         p->total, par, par / p->total, p->quiet, p->quiet_at, p->low);
}

/**
 * @brief Print the two rows of one timeline
 *
 * @param i level number from 0
 * @param p timeline
 * @return none
 */
static void print_line(int i, const pace_t *p) {
  printf("%d %s\n", i + 1, CAMPAIGN[i].name);
  printf("  busy   %s\n  health %s\n", p->mood, p->health);
}

/**
 * @brief Print the table with one row per level
 *
 * @param p one entry per level
 * @return none
 */
static void print_table(const pace_t *p) {
  printf("Seconds per level, normal, carried player\n");
  printf("level  fight  walk  look  total  par  par/t  quiet   at  lowest\n");
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    print_numbers(i, &p[i]);
}

/**
 * @brief Print the timelines
 *
 * @param p one entry per level
 * @return none
 */
static void print_lines(const pace_t *p) {
  printf("\nOne letter is %d seconds: F fight, w walk, l look\n", PACE_SLICE);
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    print_line(i, &p[i]);
}

int main(void) {
  static pace_t p[CAMPAIGN_COUNT];
  bool done = pace_campaign(1, p);
  print_table(p), print_lines(p);
  return done ? 0 : 1;
}
