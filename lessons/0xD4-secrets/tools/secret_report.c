/**
 * @file secret_report.c
 * @brief Print every secret of the campaign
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

#include "secrets.h"
#include <stdio.h>

// Short names of the items, starting at K_MEDKIT.
static const char *const NAMES[] = {
    "medkit",   "armor",    "bullets", "shells",   "rockets",   "shotgun",
    "chaingun", "launcher", "red key", "blue key", "yellow key"};

/**
 * @brief Print the items behind a hidden door
 *
 * @param s secret
 * @return none
 */
static void print_items(const secret_t *s) {
  if (s->cells > 0)
    printf("%7d ", s->cells);
  for (int k = K_MEDKIT; k <= K_KEY_YELLOW; ++k)
    if (s->gives[k] > 0)
      printf(" %s", NAMES[k - K_MEDKIT]);
  printf("\n");
}

/**
 * @brief Print where a secret is and what lies in it
 *
 * @param level level number from 0
 * @param s secret
 * @return none
 */
static void print_secret(int level, const secret_t *s) {
  printf("%5d%s", level + 1, s->line < 0 ? "  no secret" : "");
  if (s->line >= 0)
    printf("%6.1f,%4.1f%6d%6d", s->door.x, s->door.y, s->door_tile,
           s->wall_tile);
  print_items(s);
}

/**
 * @brief Print one level played with the secret and without it
 *
 * @param level level number from 0
 * @return none
 */
static void print_runs(int level) {
  secret_run_t open = secret_play(level, 1, false);
  secret_run_t shut = secret_play(level, 1, true);
  printf("%5d%9.0f%8s%7.0f%6.0f", level + 1, open.found_at,
         open.done ? "yes" : "NO", open.health, open.armor);
  printf("%9.1f%8.0f%6s%7.0f%6.0f\n", shut.closest, shut.in_view,
         shut.done ? "yes" : "NO", shut.health, shut.armor);
}

/**
 * @brief Print what the maps say about the secrets
 *
 * @param s receives one entry per level
 * @return none
 */
static void print_maps(secret_t *s) {
  printf("level  hidden door  tile  wall  cells  items\n");
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    secret_survey(i, &s[i]), print_secret(i, &s[i]);
}

/**
 * @brief Print the heading of the second table
 *
 * @param none
 * @return none
 */
static void heading(void) {
  printf("\nNew player, normal%14s%31s\n", "door open", "door walled up");
  printf("level found at    done health armor");
  printf("  closest in view  done health armor\n");
}

int main(void) {
  secret_t s[CAMPAIGN_COUNT];
  print_maps(s), heading();
  for (int i = 0; i < CAMPAIGN_COUNT; ++i)
    s[i].line >= 0 ? print_runs(i) : (void)0;
  return 0;
}
