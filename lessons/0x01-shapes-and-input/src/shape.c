/**
 * @file shape.c
 * @brief Shape showcase, player and mouse drawing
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

#include "shape.h"
#include "raylib.h"

void shape_scene(void) {
  DrawRectangle(40, 40, 120, 80, LIGHTGRAY);
  DrawRectangleLines(40, 40, 120, 80, DARKGRAY);
  DrawCircle(260, 80, 40.0f, ORANGE);
  DrawCircleLines(260, 80, 40.0f, DARKGRAY);
  DrawTriangle((Vector2){360, 40}, (Vector2){320, 120}, (Vector2){400, 120},
               SKYBLUE);
}

void shape_player(Vector2 pos, float size) {
  Rectangle r = {pos.x - size / 2.0f, pos.y - size / 2.0f, size, size};
  DrawRectangleRec(r, MAROON);
  DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
}

void shape_mouse(Vector2 pos, bool down) {
  DrawCircleLines((int)pos.x, (int)pos.y, 12.0f, DARKGRAY);
  if (down)
    DrawCircle((int)pos.x, (int)pos.y, 6.0f, MAROON);
}
