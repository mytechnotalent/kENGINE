/**
 * @file secrets.h
 * @brief Header for measuring the secrets of the campaign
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

#ifndef SECRETS_H
#define SECRETS_H

#include "campaign.h"
#include "sim.h"

/**
 * @brief The secret of one level, as the map describes it
 */
typedef struct {
  int line;           // Index of the secret line, -1 when there is none.
  Vector2 at;         // Middle of the secret line.
  Vector2 door;       // Middle of the hidden door.
  int cells;          // Floor cells behind the door.
  int gives[K_COUNT]; // Items behind the door, by kind.
  int door_tile;      // Picture on the hidden door.
  int wall_tile;      // Picture on the walls next to it.
} secret_t;

/**
 * @brief One run through a level, with or without its secret
 */
typedef struct {
  bool done;      // Whether the bot reached the exit.
  float found_at; // Second at which the secret was found, -1 for never.
  float closest;  // Shortest distance to the door while it was unopened.
  float in_view;  // Seconds with the unopened door in view, at most 8 units.
  float health;   // Health at the exit.
  float armor;    // Armor at the exit.
} secret_run_t;

/**
 * @brief Read the secret of a level from its map
 *
 * @param level 0 to CAMPAIGN_COUNT - 1
 * @param out receives the description, line is -1 without a secret
 * @return false when the map cannot be loaded
 */
bool secret_survey(int level, secret_t *out);

/**
 * @brief Let the bot play a level with a new player
 *
 * @param level 0 to CAMPAIGN_COUNT - 1
 * @param skill 0 easy, 1 normal, 2 hard
 * @param sealed true turns the hidden door into a wall first
 * @return what happened
 */
secret_run_t secret_play(int level, int skill, bool sealed);

#endif // SECRETS_H
