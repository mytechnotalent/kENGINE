/**
 * @file skill_report.c
 * @brief Print what each difficulty changes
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

#include "tuning.h"
#include <stdio.h>

// Campaigns averaged for one difficulty.
#define RUNS 40

// Enemies in table order, and the difficulties.
static const char *const NAMES[] = {"grunt", "hound",   "imp", "gunner",
                                    "brute", "warlock", "boss"};
static const char *const LEVELS[SKILLS] = {"easy", "normal", "hard"};

/**
 * @brief Print hit and interval of one enemy on every difficulty
 *
 * @param k enemy
 * @return none
 */
static void print_attack(kind_t k) {
  attack_t a[SKILLS];
  for (int s = 0; s < SKILLS; ++s)
    a[s] = tuning_attack(k, s);
  printf("%-8s", NAMES[k - K_GRUNT]);
  printf("%7.1f%7.1f%7.1f", a[0].hurt, a[1].hurt, a[2].hurt);
  printf("%9.2f%7.2f%7.2f\n", a[0].interval, a[1].interval, a[2].interval);
}

/**
 * @brief Print whether every level starts the same on every difficulty
 *
 * @param none
 * @return none
 */
static void print_starts(void) {
  int same = 0;
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    same += tuning_same_start(i);
  printf("\nLevels that start the same on every difficulty: %d of %d\n\n", same,
         CAMPAIGN_COUNT);
}

/**
 * @brief Print the averages of one difficulty
 *
 * @param skill difficulty
 * @return none
 */
static void print_campaign(int skill) {
  campaign_run_t r = tuning_campaign(skill, RUNS);
  printf("%-7s%5d%9.0f%6.1f%8.0f%7.0f%8.0f%9.1f  ", LEVELS[skill], r.won,
         r.seconds, r.hits, r.health, r.armor, r.low, r.medkits);
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    printf("%3d", r.lost[i]);
  printf("\n");
}

/**
 * @brief Print the table of single attacks
 *
 * @param none
 * @return none
 */
static void print_attacks(void) {
  printf("            health lost per hit   seconds between attacks\n");
  printf("enemy      easy normal   hard     easy normal   hard\n");
  for (int k = K_GRUNT; k <= K_BOSS; ++k)
    print_attack((kind_t)k);
}

/**
 * @brief Print the table of whole campaigns
 *
 * @param none
 * @return none
 */
static void print_campaigns(void) {
  printf("Per campaign, average of %d%42s\n", RUNS, "deaths in level");
  printf("level    won  seconds  hits  health  armor  lowest  medkits  ");
  printf("  1  2  3  4  5  6\n");
  for (int s = 0; s < SKILLS; ++s)
    print_campaign(s);
}

int main(void) {
  print_attacks(), print_starts(), print_campaigns();
  return 0;
}
