/**
 * @file doors.c
 * @brief The door sector manager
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

#include "doors.h"
#include <math.h>
#include <stddef.h>

// Movement below this is no change.
#define EPS 0.0001f

/**
 * @brief Door at a column, or NULL
 *
 * @param d doors
 * @param x column
 * @return door
 */
static door_t *at(doors_t *d, int x) {
  for (int i = 0; i < d->count; ++i)
    if (d->doors[i].x == x)
      return &d->doors[i];
  return NULL;
}

void doors_init(doors_t *d) { d->count = 0; }

bool doors_add(doors_t *d, int x, float floor, float closed, float open) {
  if (d->count >= DOOR_MAX)
    return false;
  door_t *door = &d->doors[d->count++];
  door->x = x, door->floor = floor;
  mover_init(&door->mover, closed, open, 3.0f, 1.0f);
  return true;
}

void doors_trigger(doors_t *d, int x) {
  door_t *door = at(d, x);
  if (door != NULL)
    mover_trigger(&door->mover);
}

/**
 * @brief Update one door and report whether it moved
 *
 * @param door door
 * @param dt seconds
 * @return true when the height changed
 */
static bool step_door(door_t *door, float dt) {
  float before = door->mover.height;
  mover_update(&door->mover, dt);
  return fabsf(door->mover.height - before) > EPS;
}

bool doors_update(doors_t *d, float dt) {
  bool moved = false;
  for (int i = 0; i < d->count; ++i)
    moved |= step_door(&d->doors[i], dt);
  return moved;
}

float doors_ceil(const doors_t *d, int x, float fallback) {
  for (int i = 0; i < d->count; ++i)
    if (d->doors[i].x == x)
      return d->doors[i].mover.height;
  return fallback;
}

bool doors_passable(const doors_t *d, int x, float body_height) {
  for (int i = 0; i < d->count; ++i)
    if (d->doors[i].x == x)
      return d->doors[i].mover.height - d->doors[i].floor >= body_height;
  return true;
}
