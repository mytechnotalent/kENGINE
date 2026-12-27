/**
 * @file soakrun.h
 * @brief Header for long runs with random input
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

#ifndef SOAKRUN_H
#define SOAKRUN_H

#include "soak.h"

// Number of event bits that are counted.
#define EVENT_KINDS 11

/**
 * @brief What happened in one or more runs
 */
typedef struct {
  long steps;              // Steps played.
  int done;                // Runs that reached the exit.
  int dead;                // Runs in which the player died.
  int events[EVENT_KINDS]; // How often every event happened.
  int broken;              // Runs stopped by a broken rule.
  const char *rule;        // First broken rule, NULL when all is well.
  int level, seed, tick;   // Where that happened.
} soak_result_t;

/**
 * @brief Play one level with random input and check every rule every step
 *
 * With an odd seed random hands play alone. With an even seed they take turns
 * with the bot, ten seconds each, so they get deep into the level.
 *
 * @param r result, added to
 * @param level level from 0
 * @param seed seed of the hands, also chooses the difficulty
 * @param steps most steps
 * @return none
 */
void soak_run(soak_result_t *r, int level, int seed, int steps);

#endif // SOAKRUN_H
