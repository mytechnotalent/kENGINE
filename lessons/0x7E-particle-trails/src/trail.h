/**
 * @file trail.h
 * @brief Header for position trails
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

#ifndef TRAIL_H
#define TRAIL_H

#include "raylib.h"
#include <stdbool.h>

// Maximum stored points.
#define TRAIL_MAX 16

/**
 * @brief Recent positions of a moving point, oldest first
 */
typedef struct {
  Vector2 points[TRAIL_MAX]; // Ring slots.
  int head;                  // Oldest slot.
  int count;                 // Stored.
} trail_t;

/**
 * @brief One ribbon segment
 */
typedef struct {
  Vector2 p0, p1; // Center line from older to newer.
  float alpha;    // 0 oldest, 1 newest.
} seg_t;

/**
 * @brief Empty the trail
 *
 * @param t trail
 * @return none
 */
void trail_init(trail_t *t);

/**
 * @brief Record a position, dropping the oldest when full
 *
 * @param t trail
 * @param p position
 * @return true always, for symmetry with trail_push_if
 */
bool trail_push(trail_t *t, Vector2 p);

/**
 * @brief Position by age
 *
 * @param t trail
 * @param i 0 is the oldest
 * @return position, zero when out of range
 */
Vector2 trail_at(const trail_t *t, int i);

/**
 * @brief Number of stored points
 *
 * @param t trail
 * @return count
 */
int trail_count(const trail_t *t);

/**
 * @brief Record a position only when it is far enough from the last
 *
 * @param t trail
 * @param p position
 * @param min_dist minimum distance, the first point is always accepted
 * @return true when stored
 */
bool trail_push_if(trail_t *t, Vector2 p, float min_dist);

/**
 * @brief Build the ribbon segments between stored points
 *
 * @param t trail
 * @param out receives the segments, oldest first
 * @param max capacity
 * @return number of segments written
 */
int trail_segments(const trail_t *t, seg_t *out, int max);

#endif // TRAIL_H
