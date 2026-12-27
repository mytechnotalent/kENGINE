/**
 * @file final_qa.c
 * @brief Play random games and damage saves for a long time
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

#include "damage.h"
#include "soakrun.h"
#include <stdio.h>

// Random games for each level, and the longest one in steps.
#define SEEDS 60
#define STEPS 12000
// Damaged files for each level.
#define ROUNDS 1000

/**
 * @brief Print the counters of one level
 *
 * @param name name of the level
 * @param r counters
 * @return none
 */
static void print_result(const char *name, const soak_result_t *r) {
  printf("%-14s %7ld steps %3d exits %3d deaths %6d shots %d broken\n", name,
         r->steps, r->done, r->dead, r->events[0], r->broken);
  if (r->rule != NULL)
    printf("  seed %d, step %d: %s\n", r->seed, r->tick, r->rule);
}

/**
 * @brief Play every game of one level and print a line
 *
 * @param level level from 0
 * @return number of broken games
 */
static int print_level(int level) {
  soak_result_t r = {0};
  for (int seed = 1; seed <= SEEDS; ++seed)
    soak_run(&r, level, seed, STEPS);
  print_result(CAMPAIGN[level].name, &r);
  return r.broken;
}

/**
 * @brief Damage the save of a level that has just begun
 *
 * @param level level from 0
 * @param repair true writes a matching checksum
 * @param all counters of all levels, added to
 * @return none
 */
static void add_level(int level, bool repair, damage_t *all) {
  static sim_t s;
  static flow_t f;
  flow_new(&f, 1), f.level = level, flow_enter(&f, &s);
  damage_t d = damage_try(&f, &s, ROUNDS, repair);
  all->refused += d.refused, all->accepted += d.accepted;
  all->impossible += d.impossible;
}

/**
 * @brief Damage the saves of every level and print a line
 *
 * @param repair true writes a matching checksum
 * @return files accepted
 */
static int print_damage(bool repair) {
  damage_t d = {0};
  for (int level = 0; level < CAMPAIGN_COUNT; ++level)
    add_level(level, repair, &d);
  printf("Checksum %s: %d refused, %d accepted, %d of them impossible\n",
         repair ? "repaired" : "wrong", d.refused, d.accepted, d.impossible);
  return d.accepted;
}

/**
 * @brief Run the whole final test
 *
 * @param none
 * @return 0 when no rule was broken and no damaged file was accepted
 */
int main(void) {
  int bad = 0;
  SetTraceLogLevel(LOG_NONE);
  for (int level = 0; level < CAMPAIGN_COUNT; ++level)
    bad += print_level(level);
  bad += print_damage(false), print_damage(true);
  return printf("%d problems\n", bad), bad == 0 ? 0 : 1;
}
