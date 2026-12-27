/**
 * @file shape.c
 * @brief Square and HUD drawing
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

void shape_square(float x, float y, float size, Color color) {
  Rectangle r = {x - size / 2.0f, y - size / 2.0f, size, size};
  DrawRectangleRec(r, color);
  DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
}

void shape_hud(int ticks, float alpha, int y) {
  DrawText(TextFormat("ticks: %d   alpha: %.2f", ticks, alpha), 10, y, 16,
           DARKGRAY);
  DrawText("1: 60 FPS   2: 15 FPS   3: uncapped   R: reset", 10, y + 20, 16,
           GRAY);
  DrawFPS(10, 10);
}
