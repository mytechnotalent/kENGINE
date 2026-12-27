/**
 * @file ammo_report.c
 * @brief Print ammunition found and needed per level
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

#include "supply.h"
#include <stdio.h>

// Short names of the ammunition.
static const char *const NAMES[AMMO_COUNT] = {"bullets", "shells", "rockets"};

/**
 * @brief Print one kind of ammunition of one level
 *
 * @param level level number from 1
 * @param a ammunition
 * @param r counters
 * @return none
 */
static void print_rounds(int level, int a, const rounds_t *r) {
  printf("%5d %-8s%6d%7d%6d%6d%5d%7.1f\n", level, NAMES[a], r->start, r->placed,
         r->found, r->used, r->left, supply_cover(r));
}

/**
 * @brief Print the damage on offer against the health of the enemies
 *
 * @param s one entry per level
 * @return none
 */
static void print_damage(const supply_t *s) {
  printf("level  enemy health  damage on offer  ratio\n");
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    printf("%5d%14.0f%17.0f%7.1f\n", i + 1, s[i].need, s[i].have,
           s[i].have / s[i].need);
}

/**
 * @brief Print both tables for one kind of player
 *
 * @param title text above the tables
 * @param fresh true for a new player in every level
 * @return none
 */
static void print_campaign(const char *title, bool fresh) {
  static supply_t s[CAMPAIGN_COUNT];
  printf("%s, normal%s\n", title, supply_campaign(1, fresh, s) ? "" : ", LOST");
  printf("level ammo     start placed found  used left  cover\n");
  for (int i = 0; i < CAMPAIGN_COUNT * AMMO_COUNT; ++i)
    print_rounds(i / 3 + 1, i % 3, &s[i / 3].ammo[i % 3]);
  print_damage(s);
}

int main(void) {
  print_campaign("Fresh player", true), printf("\n");
  print_campaign("Carried player", false);
  return 0;
}
