/**
 * @file rules.h
 * @brief Header for the Pong rules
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

// Ball radius in pixels.
#define BALL_R 8.0f

/**
 * @brief Whether the ball overlaps a paddle
 *
 * @param ball ball center
 * @param paddle paddle rectangle
 * @return true on overlap, touching counts
 */
bool ball_hits(Vector2 ball, Rectangle paddle);

/**
 * @brief Vertical bounce factor from where the ball hit the paddle
 *
 * @param ball ball center
 * @param paddle paddle rectangle
 * @return -1 at the top edge, 0 in the middle, 1 at the bottom, clamped
 */
float paddle_bounce(Vector2 ball, Rectangle paddle);

/**
 * @brief Flip vertical velocity when the ball crosses a wall
 *
 * @param pos ball center
 * @param vel ball velocity
 * @param height field height
 * @return adjusted velocity
 */
Vector2 wall_bounce(Vector2 pos, Vector2 vel, float height);

/**
 * @brief Who scored, if anyone
 *
 * @param ball ball center
 * @param width field width
 * @return 0 nobody, 1 left player, 2 right player
 */
int point_scored(Vector2 ball, float width);

#endif // RULES_H
