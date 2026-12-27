/**
 * @file bob.h
 * @brief Header for the weapon view bob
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

#ifndef BOB_H
#define BOB_H

#include "raylib.h"

// Sway amplitudes in pixels.
#define BOB_X 6.0f
#define BOB_Y 4.0f
// Phase in radians per pixel walked.
#define BOB_PHASE 0.05f
// Easing rate per second.
#define BOB_EASE 8.0f
// Speed that reaches full sway, in pixels per second.
#define BOB_FULL_SPEED 110.0f

/**
 * @brief The walk cycle and its strength
 */
typedef struct {
  float phase;  // Walk cycle in radians.
  float amount; // Sway strength 0..1.
} bob_t;

/**
 * @brief Start at rest, mid stride at zero
 *
 * @param b bob
 * @return none
 */
void bob_init(bob_t *b);

/**
 * @brief Advance the cycle by distance and ease the strength
 *
 * @param b bob
 * @param speed movement speed in pixels per second, 0 when idle
 * @param dt seconds since the last frame
 * @return none
 */
void bob_update(bob_t *b, float speed, float dt);

/**
 * @brief Current sway in pixels
 *
 * @param b bob
 * @return offset, zero at rest
 */
Vector2 bob_offset(const bob_t *b);

#endif // BOB_H
