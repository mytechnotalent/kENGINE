/**
 * @file arm.h
 * @brief Header for the camera boom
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef ARM_H
#define ARM_H

#include "raylib.h"

// Smoothing rate when extending, per second.
#define ARM_OUT 6.0f

/**
 * @brief A camera boom that shortens against walls
 */
typedef struct {
  float desired; // Wanted length in world units.
  float length;  // Current length.
  float min;     // Shortest length the player may ask for.
  float margin;  // Gap kept from walls.
} arm_t;

/**
 * @brief Start the arm fully extended
 *
 * @param a arm
 * @param desired wanted length
 * @param min closest allowed length
 * @param margin gap kept from walls
 * @return none
 */
void arm_init(arm_t *a, float desired, float min, float margin);

/**
 * @brief Length the arm wants this frame
 *
 * @param a arm
 * @param hit distance to the wall, negative when nothing was hit
 * @return hit minus the margin, from 0 to the desired length
 */
float arm_target(const arm_t *a, float hit);

/**
 * @brief Shorten at once or ease the length toward the target
 *
 * Pulls in at once, so the eye is never behind the wall, and extends slowly.
 *
 * @param a arm
 * @param hit distance to the wall, negative when nothing was hit
 * @param dt seconds since the last frame
 * @return none
 */
void arm_update(arm_t *a, float hit, float dt);

/**
 * @brief Camera position at the end of the arm
 *
 * @param target pivot point
 * @param dir unit direction from the pivot to the camera
 * @param a arm
 * @return eye position
 */
Vector3 arm_eye(Vector3 target, Vector3 dir, const arm_t *a);

#endif // ARM_H
