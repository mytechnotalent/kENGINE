/**
 * @file cursor.c
 * @brief A mouse cursor with a hotspot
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

#include "cursor.h"

/**
 * @brief Keep a value in a range
 *
 * @param v value
 * @param lo lowest
 * @param hi highest
 * @return v, lo or hi
 */
static int clamp_axis(int v, int lo, int hi) {
  if (v > hi)
    v = hi;
  return v < lo ? lo : v;
}

void cursor_init(cursor_t *c, int w, int h, int hot_x, int hot_y) {
  c->x = 0, c->y = 0;
  c->w = w > 0 ? w : 1;
  c->h = h > 0 ? h : 1;
  c->hot_x = clamp_axis(hot_x, 0, c->w - 1);
  c->hot_y = clamp_axis(hot_y, 0, c->h - 1);
}

void cursor_move(cursor_t *c, int x, int y) {
  c->x = x;
  c->y = y;
}

void cursor_clamp(cursor_t *c, int screen_w, int screen_h) {
  c->x = clamp_axis(c->x, 0, screen_w - 1);
  c->y = clamp_axis(c->y, 0, screen_h - 1);
}

int cursor_x(const cursor_t *c) { return c->x; }

int cursor_y(const cursor_t *c) { return c->y; }

int cursor_left(const cursor_t *c) { return c->x - c->hot_x; }

int cursor_top(const cursor_t *c) { return c->y - c->hot_y; }
