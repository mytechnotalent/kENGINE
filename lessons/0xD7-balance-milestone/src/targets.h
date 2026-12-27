/**
 * @file targets.h
 * @brief Header for the written targets of the balance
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

#ifndef TARGETS_H
#define TARGETS_H

#include "campaign.h"
#include "sim.h"

// Number of difficulties.
#define SKILLS 3
// Campaigns played on each difficulty.
#define TARGET_RUNS 10
// Number of targets.
#define TARGET_COUNT 12

/**
 * @brief Sums over the campaigns of one difficulty
 */
typedef struct {
  int won;                       // Campaigns that reached the end.
  int played[CAMPAIGN_COUNT];    // Times each level was entered.
  float seconds[CAMPAIGN_COUNT]; // Time spent in each level.
  float health[CAMPAIGN_COUNT];  // Health lost in each level.
  float bullets[CAMPAIGN_COUNT]; // Bullets at the entrance of each level.
  float boss;                    // Seconds between seeing and killing the boss.
  int empty;                     // Pulls of the trigger without a round.
  tally_t tally;                 // Kills, items and secrets.
} measure_t;

/**
 * @brief One promise about the finished game
 */
typedef struct {
  const char *text; // What is promised, with its unit.
  float min, max;   // Range that keeps the promise.
  bool known;       // True for a miss that is written down and accepted.
} target_t;

/**
 * @brief The targets of the finished game
 */
extern const target_t TARGETS[TARGET_COUNT];

/**
 * @brief Let the bot play TARGET_RUNS campaigns on every difficulty
 *
 * A campaign ends with the first death.
 *
 * @param m one entry per difficulty
 * @return false when a map cannot be loaded
 */
bool targets_measure(measure_t m[SKILLS]);

/**
 * @brief Value that belongs to one target
 *
 * @param m measurements of all difficulties
 * @param i target index
 * @return measured value
 */
float targets_value(const measure_t m[SKILLS], int i);

/**
 * @brief Whether a value keeps the promise of a target
 *
 * @param i target index
 * @param value measured value
 * @return true between min and max, both included
 */
bool targets_met(int i, float value);

#endif // TARGETS_H
