/**
 * @file body.h
 * @brief Header for the vertical body physics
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

#ifndef BODY_PHYSICS_H
#define BODY_PHYSICS_H

#include <stdbool.h>

// Gravity in units per second squared.
#define GRAVITY 22.0f
// Height of the body in units.
#define BODY_HEIGHT 1.8f
// Jump speed in units per second.
#define JUMP 8.0f

/**
 * @brief Floor and ceiling of a space
 */
typedef struct {
  float floor; // Floor height.
  float ceil;  // Ceiling height.
} bounds_t;

/**
 * @brief Feet position and vertical velocity
 */
typedef struct {
  float z;       // Feet height.
  float vz;      // Vertical velocity.
  bool grounded; // On the floor.
} body_t;

/**
 * @brief One gravity step against a space
 *
 * @param b body
 * @param s space
 * @param dt seconds
 * @return none
 */
void body_step(body_t *b, bounds_t s, float dt);

/**
 * @brief Jump if grounded
 *
 * @param b body
 * @return true when it jumped
 */
bool body_jump(body_t *b);

/**
 * @brief Eye height for a camera
 *
 * @param b body
 * @param eye eye offset above the feet
 * @return world height
 */
float body_eye(const body_t *b, float eye);

#endif // BODY_PHYSICS_H
