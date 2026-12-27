/**
 * @file rules.h
 * @brief Header for the game rules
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

#ifndef RULES_H
#define RULES_H

#include "raylib.h"
#include <stdbool.h>

// Maximum enemy speed in pixels per second.
#define RULES_MAX_SPEED 260.0f
// Smallest enemy spawn interval in seconds.
#define RULES_MIN_SPAWN 0.3f

/**
 * @brief Whether a circle overlaps a rectangle
 *
 * @param c circle center
 * @param r radius
 * @param box rectangle
 * @return true on overlap, touching counts
 */
bool rules_circle_rect(Vector2 c, float r, Rectangle box);

/**
 * @brief Whether two circles overlap
 *
 * @param a first center
 * @param ra first radius
 * @param b second center
 * @param rb second radius
 * @return true on overlap, touching counts
 */
bool rules_circle_circle(Vector2 a, float ra, Vector2 b, float rb);

/**
 * @brief Enemy speed for a number of coins
 *
 * @param coins coins collected
 * @return speed in pixels per second, capped
 */
float rules_enemy_speed(int coins);

/**
 * @brief Seconds between enemy spawns for a number of coins
 *
 * @param coins coins collected
 * @return interval in seconds, floored
 */
float rules_spawn_every(int coins);

/**
 * @brief Score from collected coins and survival time
 *
 * @param coins coins collected
 * @param time seconds survived
 * @return points
 */
int rules_score(int coins, float time);

#endif // RULES_H
