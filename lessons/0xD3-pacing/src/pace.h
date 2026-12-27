/**
 * @file pace.h
 * @brief Header for the timeline of a level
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

#ifndef PACE_H
#define PACE_H

#include "campaign.h"
#include "sim.h"

// Seconds behind one letter of the timeline.
#define PACE_SLICE 2
// Most letters in one timeline: ten minutes.
#define PACE_MAX 300

/**
 * @brief What the player is busy with
 */
typedef enum {
  PACE_FIGHT, // A living enemy is in sight.
  PACE_WALK,  // Nobody in sight, the feet move.
  PACE_LOOK,  // Nobody in sight, the feet rest: turning, waiting for a door.
  PACE_COUNT, // Number of moods.
} mood_t;

/**
 * @brief One level as a player lives through it
 */
typedef struct {
  float seconds[PACE_COUNT]; // Time spent in each mood.
  float total;               // Length of the level.
  float quiet;               // Longest time without an enemy in sight.
  float quiet_at;            // Second at which that time began.
  float low;                 // Lowest health.
  int slices;                // Letters used below.
  char mood[PACE_MAX + 1];   // F, w or l for each slice.
  char health[PACE_MAX + 1]; // Health in tens at the end of each slice, 0 to 9.
  bool done;                 // Whether the bot reached the exit.
} pace_t;

/**
 * @brief Play all levels with a carried player and draw their timelines
 *
 * @param skill 0 easy, 1 normal, 2 hard
 * @param out one entry per level
 * @return true when every level was finished
 */
bool pace_campaign(int skill, pace_t out[CAMPAIGN_COUNT]);

#endif // PACE_H
