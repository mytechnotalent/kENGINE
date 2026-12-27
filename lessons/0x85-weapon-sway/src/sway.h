/**
 * @file sway.h
 * @brief Header for the weapon sway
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

#ifndef SWAY_H
#define SWAY_H

#include "raylib.h"

// Pixels of lag per radian per second of look speed.
#define SWAY_GAIN 4.0f
// Maximum lag length in pixels.
#define SWAY_MAX 10.0f
// Easing rate per second.
#define SWAY_EASE 12.0f

/**
 * @brief The gun's lag behind the look
 */
typedef struct {
  Vector2 offset; // Current lag in pixels.
} sway_t;

/**
 * @brief Start centered
 *
 * @param s sway
 * @return none
 */
void sway_init(sway_t *s);

/**
 * @brief Lag toward the opposite of the look speed
 *
 * The lag target depends on the look velocity, so a frame-rate change
 * does not change how far the gun trails at a given turn speed.
 *
 * @param s sway
 * @param look look change this frame in radians
 * @param dt seconds since the last frame
 * @return none
 */
void sway_update(sway_t *s, Vector2 look, float dt);

/**
 * @brief Current lag in pixels
 *
 * @param s sway
 * @return offset, zero when centered
 */
Vector2 sway_offset(const sway_t *s);

#endif // SWAY_H
