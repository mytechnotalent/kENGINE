/**
 * @file inputdev.c
 * @brief Device-independent input helpers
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

#include "inputdev.h"
#include <math.h>

Vector2 stick_deadzone(float x, float y, float dead) {
  float len = sqrtf(x * x + y * y);
  dead = dead < 0.0f ? 0.0f : (dead > 0.99f ? 0.99f : dead);
  if (len <= dead || len == 0.0f)
    return (Vector2){0, 0};
  float scale = fminf((len - dead) / (1.0f - dead), 1.0f) / len;
  return (Vector2){x * scale, y * scale};
}

float axis_from(bool pos, bool neg) { return (float)pos - (float)neg; }

bool any_down(const bool *buttons, int count) {
  for (int i = 0; i < count; ++i)
    if (buttons[i])
      return true;
  return false;
}

bool button_pressed(button_t *b, bool down) {
  bool pressed = down && !b->down;
  b->prev = b->down;
  b->down = down;
  return pressed;
}

bool button_released(const button_t *b) { return b->prev && !b->down; }
