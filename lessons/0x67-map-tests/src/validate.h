/**
 * @file validate.h
 * @brief Header for the map validator
 * @author Kevin Thomas
 * @date 2026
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef VALIDATE_H
#define VALIDATE_H

#include "tiledmap.h"
#include <stdbool.h>

// Maximum issues recorded.
#define ISSUE_MAX 16

/**
 * @brief Kinds of map problem
 */
typedef enum {
  ISSUE_LOAD,          // The loader refused the map.
  ISSUE_SIZE,          // Dimensions missing or too large.
  ISSUE_UNDEFINED,     // Cell uses a sector with no definition.
  ISSUE_HEIGHTS,       // Floor is not below ceiling.
  ISSUE_SPAWN_MISSING, // No player_start thing.
  ISSUE_SPAWN_SOLID,   // Spawn is outside or in a wall.
  ISSUE_THING_OUTSIDE, // Thing lies outside the grid.
  ISSUE_UNREACHABLE,   // Open cell not reachable from the spawn.
  ISSUE_TAG,           // Linedef tag that no sector has.
  ISSUE_DROPPED,       // Objects the loader had no room for or could not read.
  ISSUE_KINDS,         // Number of kinds.
} issue_kind_t;

/**
 * @brief One problem
 */
typedef struct {
  issue_kind_t kind; // What is wrong.
  int x, y;          // Where, -1 when global.
} issue_t;

/**
 * @brief Everything found in one pass
 */
typedef struct {
  issue_t list[ISSUE_MAX]; // Problems in discovery order.
  int count;               // Problems recorded.
} report_t;

/**
 * @brief Run every rule over a map from tiled_load
 *
 * A map the loader gave up on early has no cells, so it gets one ISSUE_LOAD
 * and no other rule runs.
 *
 * @param m map
 * @param r report, reset first
 * @return none
 */
void validate_map(const tiled_map_t *m, report_t *r);

/**
 * @brief Whether a report found nothing
 *
 * @param r report
 * @return true when clean
 */
bool report_ok(const report_t *r);

/**
 * @brief Short name of an issue kind
 *
 * @param k kind
 * @return name, or "?" when out of range
 */
const char *issue_name(issue_kind_t k);

#endif // VALIDATE_H
