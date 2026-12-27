/**
 * @file gunrange.h
 * @brief Header for measuring weapons on a firing range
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

#ifndef GUNRANGE_H
#define GUNRANGE_H

#include "sim.h"

// Number of distances in the tables.
#define RANGE_COUNT 4
// Runs averaged for one time to kill.
#define RANGE_RUNS 25

/**
 * @brief Distances of the tables, in units
 */
extern const float RANGE_AT[RANGE_COUNT];

/**
 * @brief What a weapon does when the trigger stays down
 */
typedef struct {
  float paper;    // Damage per second if every pellet hits, from the table.
  float real;     // Damage per second that arrived.
  float per_shot; // Damage of one shot that arrived.
  float share;    // Part of the table damage that arrived, 0 to 1.
} range_rate_t;

/**
 * @brief What it takes to kill one enemy
 */
typedef struct {
  float shots;   // Shots fired, averaged over the runs.
  float seconds; // Seconds from the first shot to the kill, averaged.
  int kills;     // Runs that ended with a kill, RANGE_RUNS when all did.
} range_kill_t;

/**
 * @brief Load the firing range: the arena of level six without its things
 *
 * @param none
 * @return false when the map cannot be loaded
 */
bool range_open(void);

/**
 * @brief Fire at a target that never falls for ten seconds
 *
 * @param weapon weapon_id_t
 * @param kind enemy that serves as the target, its size matters
 * @param distance units between player and target
 * @return measured rates
 */
range_rate_t range_rate(int weapon, kind_t kind, float distance);

/**
 * @brief Kill an enemy that is held in place, RANGE_RUNS times
 *
 * @param weapon weapon_id_t
 * @param kind enemy
 * @param distance units between player and enemy
 * @return averages
 */
range_kill_t range_kill(int weapon, kind_t kind, float distance);

#endif // GUNRANGE_H
