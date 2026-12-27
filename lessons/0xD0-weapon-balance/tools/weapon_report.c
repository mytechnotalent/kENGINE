/**
 * @file weapon_report.c
 * @brief Print what every weapon does at every distance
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

#include "gunrange.h"
#include <stdio.h>

// Kinds of enemies.
#define ENEMIES (K_BOSS - K_GRUNT + 1)

// Enemies in table order.
static const char *const NAMES[ENEMIES] = {"grunt", "hound",   "imp", "gunner",
                                           "brute", "warlock", "boss"};

/**
 * @brief Print the measured damage of one weapon at every distance
 *
 * @param w weapon_id_t
 * @return none
 */
static void print_rate(int w) {
  printf("%-9s%7.1f", WEAPONS[w].name, range_rate(w, K_GRUNT, 2.0f).paper);
  for (int d = 0; d < RANGE_COUNT; ++d) {
    range_rate_t r = range_rate(w, K_GRUNT, RANGE_AT[d]);
    printf("%7.1f %3.0f%%", r.real, r.share * 100.0f);
  }
  printf("\n");
}

/**
 * @brief Print shots and seconds for one weapon against one enemy
 *
 * @param w weapon_id_t
 * @param e enemy number from 0
 * @return none
 */
static void print_kill(int w, int e) {
  printf("%-9s%-7s", WEAPONS[w].name, NAMES[e]);
  for (int d = 0; d < RANGE_COUNT; ++d) {
    range_kill_t r = range_kill(w, (kind_t)(K_GRUNT + e), RANGE_AT[d]);
    printf("%6.1f %5.2f", r.shots, r.seconds);
  }
  printf("\n");
}

/**
 * @brief Print what one rocket takes from each enemy
 *
 * @param none
 * @return none
 */
static void print_rockets(void) {
  printf("\nDamage of one rocket that hits, %.0f in the table\n",
         WEAPONS[WEAPON_LAUNCHER].damage);
  for (int e = 0; e < ENEMIES; ++e)
    printf("%-9s%7.1f\n", NAMES[e],
           range_rate(WEAPON_LAUNCHER, (kind_t)(K_GRUNT + e), 5.0f).per_shot);
}

/**
 * @brief Print a heading with one column per distance
 *
 * @param title text above the table
 * @param left text of the columns on the left
 * @return none
 */
static void heading(const char *title, const char *left) {
  printf("%s\n%s", title, left);
  for (int d = 0; d < RANGE_COUNT; ++d)
    printf("%6.0f units", RANGE_AT[d]);
  printf("\n");
}

/**
 * @brief Print the table of damage per second
 *
 * @param none
 * @return none
 */
static void print_rates(void) {
  heading("Damage per second against a grunt", "weapon     table");
  for (int w = 0; w < WEAPON_COUNT; ++w)
    print_rate(w);
}

/**
 * @brief Print the table of shots and seconds
 *
 * @param none
 * @return none
 */
static void print_kills(void) {
  heading("\nShots and seconds to kill", "weapon   enemy  ");
  for (int i = 0; i < WEAPON_COUNT * ENEMIES; ++i)
    print_kill(i / ENEMIES, i % ENEMIES);
}

int main(void) {
  if (!range_open())
    return 1;
  print_rates(), print_kills(), print_rockets();
  return 0;
}
