/**
 * @file screen.c
 * @brief The screen stack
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

#include "screen.h"

void screen_init(screens_t *s) {
  s->stack[0] = SCREEN_TITLE;
  s->depth = 1;
}

/**
 * @brief Whether a screen kind is valid
 *
 * @param k kind
 * @return true when in range
 */
static bool valid(screen_kind_t k) { return k >= 0 && k < SCREEN_COUNT; }

bool screen_push(screens_t *s, screen_kind_t k) {
  if (!valid(k) || s->depth >= SCREEN_MAX)
    return false;
  s->stack[s->depth++] = k;
  return true;
}

bool screen_pop(screens_t *s) {
  if (s->depth <= 1)
    return false;
  --s->depth;
  return true;
}

bool screen_replace(screens_t *s, screen_kind_t k) {
  if (!valid(k) || s->depth == 0)
    return false;
  s->stack[s->depth - 1] = k;
  return true;
}

void screen_home(screens_t *s) { screen_init(s); }

screen_kind_t screen_below(const screens_t *s) {
  if (s->depth < 2)
    return SCREEN_COUNT;
  return s->stack[s->depth - 2];
}

screen_kind_t screen_top(const screens_t *s) {
  if (s->depth == 0)
    return SCREEN_TITLE;
  return s->stack[s->depth - 1];
}

/**
 * @brief Search the stack for a kind
 *
 * @param s screens
 * @param k kind
 * @return true when present
 */
static bool find(const screens_t *s, screen_kind_t k) {
  for (int i = 0; i < s->depth; ++i)
    if (s->stack[i] == k)
      return true;
  return false;
}

bool screen_has(const screens_t *s, screen_kind_t k) { return find(s, k); }
