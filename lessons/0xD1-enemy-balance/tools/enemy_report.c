/**
 * @file enemy_report.c
 * @brief Print what every enemy costs the player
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

#include "duel.h"
#include <stdio.h>

// Enemies in table order.
static const char *const NAMES[] = {"grunt", "hound",   "imp", "gunner",
                                    "brute", "warlock", "boss"};
// Titles of the two tables.
static const char *const TITLES[KIT_COUNT] = {"Pistol only", "All weapons"};

/**
 * @brief Print one enemy on the three difficulties
 *
 * @param k enemy
 * @param kit weapons
 * @return none
 */
static void print_enemy(kind_t k, kit_t kit) {
  duel_t d[3] = {duel_fight(k, 0, kit), duel_fight(k, 1, kit),
                 duel_fight(k, 2, kit)};
  printf("%-8s%7.1f%8.1f", NAMES[k - K_GRUNT], d[0].cost, d[1].cost);
  printf("%8.1f%8.0f%7.1f%9.1f%9.1f\n", d[2].cost, d[2].worst, d[1].hits,
         d[1].seconds, d[1].closest);
}

/**
 * @brief Print the table of one kit
 *
 * @param kit weapons
 * @return none
 */
static void print_kit(kit_t kit) {
  printf("%s: health lost in one duel, average of %d\n", TITLES[kit],
         DUEL_RUNS);
  printf("enemy      easy  normal    hard   worst   hits  seconds  closest\n");
  for (int k = K_GRUNT; k <= K_BOSS; ++k)
    print_enemy((kind_t)k, kit);
}

int main(void) {
  if (!duel_open())
    return 1;
  print_kit(KIT_PISTOL), printf("\n"), print_kit(KIT_ALL);
  return 0;
}
