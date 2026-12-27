/**
 * @file follow.h
 * @brief Header for the follow camera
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

#ifndef FOLLOW_H
#define FOLLOW_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief A camera that follows a target with a dead zone and look-ahead
 */
typedef struct {
  Vector2 pos;  // Camera center in world units.
  Vector2 dead; // Dead zone size in world units.
  float ahead;  // Look-ahead distance.
  float smooth; // Follow rate per second.
  bool leading; // Running ahead of a moving target.
} follow_t;

/**
 * @brief Start the camera
 *
 * @param c camera
 * @param start initial center
 * @param dead dead zone size
 * @param ahead look-ahead distance
 * @param smooth follow rate per second
 * @return none
 */
void follow_init(follow_t *c, Vector2 start, Vector2 dead, float ahead,
                 float smooth);

/**
 * @brief Where the camera should move this frame
 *
 * A target resting or moving inside the dead zone leaves the camera alone.
 * Once a moving target leaves the zone the goal is ahead of it, until it stops.
 *
 * @param c camera
 * @param target point to follow
 * @param velocity target velocity, for look-ahead
 * @return new camera center
 */
Vector2 follow_goal(const follow_t *c, Vector2 target, Vector2 velocity);

/**
 * @brief Smooth the camera toward the goal
 *
 * @param c camera
 * @param target point to follow
 * @param velocity target velocity
 * @param dt seconds since the last frame
 * @return none
 */
void follow_update(follow_t *c, Vector2 target, Vector2 velocity, float dt);

/**
 * @brief Keep a camera of a given half size inside a world
 *
 * @param pos camera center
 * @param half half the view size
 * @param world world rectangle
 * @return clamped center, centered when the world is smaller than the view
 */
Vector2 follow_clamp(Vector2 pos, Vector2 half, Rectangle world);

#endif // FOLLOW_H
