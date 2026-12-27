/**
 * @file room.h
 * @brief Header for the room and its gate walls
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

#ifndef ROOM_H
#define ROOM_H

#include "raylib.h"
#include <stdbool.h>

// Room edges in pixels.
#define ROOM_LEFT 20
#define ROOM_TOP 50
#define ROOM_WIDTH 760
#define ROOM_HEIGHT 380
// Gate column width, and the doorway inside it.
#define GATE_W 18
#define GATE_TOP 180
#define GATE_H 80

/**
 * @brief The doorway of a gate column
 *
 * @param x left edge of the column
 * @return rectangle the door fills
 */
Rectangle room_door(float x);

/**
 * @brief Whether a point is outside the room or inside a gate wall
 *
 * @param gates left edge of every gate column
 * @param n number of gates
 * @param p point in pixels
 * @return true when solid, a doorway is never solid here
 */
bool room_wall(const float *gates, int n, Vector2 p);

#endif // ROOM_H
