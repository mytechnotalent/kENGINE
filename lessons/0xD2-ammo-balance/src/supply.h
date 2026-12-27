/**
 * @file supply.h
 * @brief Header for comparing ammunition found and needed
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

#ifndef SUPPLY_H
#define SUPPLY_H

#include "campaign.h"
#include "sim.h"

/**
 * @brief One kind of ammunition during one level
 */
typedef struct {
  int start;  // Rounds at the entrance.
  int placed; // Rounds that lie in the level, weapons included.
  int found;  // Rounds that the bot could take.
  int used;   // Rounds that the bot fired.
  int left;   // Rounds at the exit.
} rounds_t;

/**
 * @brief All ammunition during one level
 */
typedef struct {
  rounds_t ammo[AMMO_COUNT]; // By kind.
  float need;                // Health of all enemies together.
  float have;                // Damage in start and placed, if all hits.
  int empty;                 // Pulls of the trigger without a round.
  bool done;                 // Whether the bot reached the exit.
} supply_t;

/**
 * @brief Play all levels and count every round
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @param fresh true starts every level with a new player, false carries on
 * @param out one entry per level
 * @return true when every level was finished
 */
bool supply_campaign(int skill, bool fresh, supply_t out[CAMPAIGN_COUNT]);

/**
 * @brief How many times over the rounds on offer cover the rounds used
 *
 * @param r one kind of ammunition
 * @return start and placed divided by used, 0 when none was used
 */
float supply_cover(const rounds_t *r);

#endif // SUPPLY_H
