/**
 * @file room.c
 * @brief The room and its gate walls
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

#include "room.h"

Rectangle room_door(float x) {
  return (Rectangle){x, GATE_TOP, GATE_W, GATE_H};
}

/**
 * @brief Whether a point is in a gate column but not in its doorway
 *
 * @param x left edge of the column
 * @param p point in pixels
 * @return true inside the wall part
 */
static bool in_gate(float x, Vector2 p) {
  Rectangle column = {x, ROOM_TOP, GATE_W, ROOM_HEIGHT};
  return CheckCollisionPointRec(p, column) &&
         !CheckCollisionPointRec(p, room_door(x));
}

bool room_wall(const float *gates, int n, Vector2 p) {
  Rectangle room = {ROOM_LEFT, ROOM_TOP, ROOM_WIDTH, ROOM_HEIGHT};
  bool solid = !CheckCollisionPointRec(p, room);
  for (int i = 0; i < n; ++i)
    solid = solid || in_gate(gates[i], p);
  return solid;
}
