/**
 * @file stairs.h
 * @brief Header for stair sequences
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

#ifndef STAIRS_H
#define STAIRS_H

#include <stdbool.h>

// Maximum steps.
#define STAIR_MAX 8

/**
 * @brief A run of steps
 */
typedef struct {
  float heights[STAIR_MAX]; // Step heights, bottom to top.
  int count;                // Steps.
} stairs_t;

/**
 * @brief Build a run of steps
 *
 * @param s stairs
 * @param steps number of steps, capped at STAIR_MAX
 * @param first height of the first step
 * @param rise height gained per step, negative descends
 * @return false when steps is not positive
 */
bool stairs_build(stairs_t *s, int steps, float first, float rise);

/**
 * @brief Step containing a height
 *
 * @param s stairs
 * @param height height
 * @return index of the highest step at or below it, or -1 when empty
 */
int stairs_index(const stairs_t *s, float height);

/**
 * @brief Whether the player can walk from one height to another
 *
 * @param from height of the feet
 * @param to height of the next floor
 * @param max_rise highest step up
 * @return true for any drop and for a rise within the limit
 */
bool stairs_can_step(float from, float to, float max_rise);

/**
 * @brief Whether every step is climbable
 *
 * @param s stairs
 * @param max_rise maximum rise between steps
 * @return true when all gaps are within the limit
 */
bool stairs_climbable(const stairs_t *s, float max_rise);

/**
 * @brief Total height change
 *
 * @param s stairs
 * @return last minus first, 0 when empty
 */
float stairs_total(const stairs_t *s);

#endif // STAIRS_H
