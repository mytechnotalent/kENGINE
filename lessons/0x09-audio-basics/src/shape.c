/**
 * @file shape.c
 * @brief Key row and HUD drawing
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

/**
 * @brief Draw one key box
 *
 * @param x left edge in pixels
 * @param name key label
 * @return none
 */
static void draw_key(int x, const char *name) {
  DrawRectangle(x, 120, 70, 70, LIGHTGRAY);
  DrawRectangleLines(x, 120, 70, 70, DARKGRAY);
  DrawText(name, x + 28, 140, 24, DARKGRAY);
}

void shape_keys(void) {
  static const char *names[NOTES] = {"A", "S", "D", "F", "G", "H", "J", "K"};
  for (int i = 0; i < NOTES; ++i)
    draw_key(40 + i * 90, names[i]);
}

void shape_hud(float volume) {
  DrawText(TextFormat("master volume: %d%%", (int)(volume * 100.0f)), 10, 40,
           16, DARKGRAY);
  DrawFPS(10, 10);
}
