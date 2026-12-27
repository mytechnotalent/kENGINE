/**
 * @file input.c
 * @brief Keyboard axes and one-shot keys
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

#include "input.h"
#include "raylib.h"

float input_x(void) {
  float x = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  x -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  return x;
}

float input_y(void) {
  float y = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  y -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  return y;
}

bool input_reset(void) { return IsKeyPressed(KEY_R); }
