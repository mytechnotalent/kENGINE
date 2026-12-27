/**
 * @file doors.h
 * @brief Header for the door sector manager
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#ifndef DOORS_H
#define DOORS_H

#include "mover.h"
#include <stdbool.h>

// Maximum doors.
#define DOOR_MAX 4

/**
 * @brief A door sector with a moving ceiling
 */
typedef struct {
  int x;         // Column on the map.
  float floor;   // Floor height.
  mover_t mover; // Ceiling mover.
} door_t;

/**
 * @brief A set of door sectors
 */
typedef struct {
  door_t doors[DOOR_MAX]; // Doors.
  int count;              // Doors added.
} doors_t;

/**
 * @brief Empty the set
 *
 * @param d doors
 * @return none
 */
void doors_init(doors_t *d);

/**
 * @brief Add a door
 *
 * @param d doors
 * @param x column
 * @param floor floor height
 * @param closed closed ceiling
 * @param open open ceiling
 * @return false when full
 */
bool doors_add(doors_t *d, int x, float floor, float closed, float open);

/**
 * @brief Trigger the door at a column
 *
 * @param d doors
 * @param x column
 * @return none
 */
void doors_trigger(doors_t *d, int x);

/**
 * @brief Advance every door
 *
 * @param d doors
 * @param dt seconds since the last frame
 * @return true when any ceiling moved, so geometry needs a rebuild
 */
bool doors_update(doors_t *d, float dt);

/**
 * @brief Ceiling at a column
 *
 * @param d doors
 * @param x column
 * @param fallback value when no door is there
 * @return ceiling height
 */
float doors_ceil(const doors_t *d, int x, float fallback);

/**
 * @brief Whether a body of a given height fits through the door
 *
 * @param d doors
 * @param x column
 * @param body_height height to fit
 * @return true when the opening is tall enough
 */
bool doors_passable(const doors_t *d, int x, float body_height);

#endif // DOORS_H
