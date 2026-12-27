/**
 * @file duel.h
 * @brief Header for measuring what an enemy costs the player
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

#ifndef DUEL_H
#define DUEL_H

#include "sim.h"

// Fights averaged for one line of the table.
#define DUEL_RUNS 25

/**
 * @brief What the player carries into a duel
 */
typedef enum {
  KIT_PISTOL, // Only the weapon of a new game.
  KIT_ALL,    // All four weapons, the bot chooses.
  KIT_COUNT,  // Number of kits.
} kit_t;

/**
 * @brief Where the player starts: the free strip along the west wall
 */
extern const Vector2 DUEL_HERE;

/**
 * @brief Corners of the field in which the enemy starts, 5 to 10 units away
 */
extern const Vector2 DUEL_MIN, DUEL_MAX;

/**
 * @brief Averages over DUEL_RUNS fights
 */
typedef struct {
  float cost;    // Health lost, may be more than 100.
  float worst;   // Health lost in the worst fight.
  float hits;    // Steps in which the player was hurt.
  float seconds; // Length of the fight.
  float closest; // Shortest distance between the two in any fight.
  int wins;      // Fights in which the enemy fell in time.
} duel_t;

/**
 * @brief Load the arena of level six without its things
 *
 * @param none
 * @return false when the map cannot be loaded
 */
bool duel_open(void);

/**
 * @brief Let the bot fight one enemy, DUEL_RUNS times
 *
 * Lost health is counted and given back at once, so a fight never ends early.
 *
 * @param kind enemy
 * @param skill 0 easy, 1 normal, 2 hard
 * @param kit weapons
 * @return averages
 */
duel_t duel_fight(kind_t kind, int skill, kit_t kit);

#endif // DUEL_H
