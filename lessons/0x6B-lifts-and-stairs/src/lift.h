/**
 * @file lift.h
 * @brief Header for the moving floor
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

#ifndef LIFT_H
#define LIFT_H

#include "mover.h"
#include <stdbool.h>

/**
 * @brief A moving floor
 */
typedef struct {
  mover_t mover; // The floor height.
} lift_t;

/**
 * @brief Start at the low stop
 *
 * @param l lift
 * @param low bottom height
 * @param high top height
 * @return none
 */
void lift_init(lift_t *l, float low, float high);

/**
 * @brief Ask the lift to move
 *
 * @param l lift
 * @return none
 */
void lift_trigger(lift_t *l);

/**
 * @brief Advance the lift and report how far it moved
 *
 * @param l lift
 * @param dt seconds since the last frame
 * @param delta receives the height change this frame
 * @return true when the height changed
 */
bool lift_update(lift_t *l, float dt, float *delta);

/**
 * @brief Current floor height
 *
 * @param l lift
 * @return height
 */
float lift_height(const lift_t *l);

/**
 * @brief Whether feet at a height are standing on the platform
 *
 * @param l lift
 * @param feet height of the feet
 * @return true when they touch
 */
bool lift_supports(const lift_t *l, float feet);

#endif // LIFT_H
