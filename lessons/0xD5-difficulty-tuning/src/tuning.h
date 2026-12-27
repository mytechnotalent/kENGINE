/**
 * @file tuning.h
 * @brief Header for comparing the three difficulties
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

#ifndef TUNING_H
#define TUNING_H

#include "campaign.h"
#include "sim.h"

// Number of difficulties.
#define SKILLS 3

/**
 * @brief How one enemy hits a player who stands still
 */
typedef struct {
  float hurt;     // Health lost by one hit.
  float interval; // Seconds between two attacks.
} attack_t;

/**
 * @brief One difficulty over whole campaigns, averages per campaign
 */
typedef struct {
  int won;                  // Campaigns that reached the end.
  int lost[CAMPAIGN_COUNT]; // Campaigns that ended with a death, by level.
  float seconds;            // Playing time.
  float hits;               // Steps in which the player was hurt.
  float health;             // Health lost.
  float armor;              // Armor lost.
  float low;                // Lowest health in any campaign.
  float medkits;            // Medkits taken.
} campaign_run_t;

/**
 * @brief Measure one enemy against a player who does not move
 *
 * @param kind enemy
 * @param skill 0 easy, 1 normal, 2 hard
 * @return size and pace of the attacks
 */
attack_t tuning_attack(kind_t kind, int skill);

/**
 * @brief Whether a level starts the same on every difficulty
 *
 * @param level 0 to CAMPAIGN_COUNT - 1
 * @return true when player, things and heights are equal
 */
bool tuning_same_start(int level);

/**
 * @brief Let the bot play several campaigns
 *
 * A campaign ends with the first death. The bot would only repeat the lost
 * fight: from the same start it makes the same decisions again.
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @param runs number of campaigns, at least 1
 * @return averages
 */
campaign_run_t tuning_campaign(int skill, int runs);

#endif // TUNING_H
