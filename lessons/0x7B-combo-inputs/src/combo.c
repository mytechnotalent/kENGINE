/**
 * @file combo.c
 * @brief Combo input matching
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "combo.h"

void combo_init(combo_state_t *s) { s->count = 0, s->left = 0.0f; }

/**
 * @brief Drop the oldest press
 *
 * @param s state, not empty
 * @return none
 */
static void shift_left(combo_state_t *s) {
  --s->count;
  for (int i = 0; i < s->count; ++i)
    s->history[i] = s->history[i + 1];
}

void combo_push(combo_state_t *s, int action) {
  if (s->count == COMBO_LEN)
    shift_left(s);
  s->history[s->count++] = action;
  s->left = COMBO_WINDOW;
}

void combo_age(combo_state_t *s, float dt) {
  s->left -= dt;
  if (s->left <= 0.0f)
    s->count = 0;
}

/**
 * @brief Whether the history ends with a definition's steps
 *
 * @param s state
 * @param d definition
 * @return true on a match
 */
static bool suffix_matches(const combo_state_t *s, const combo_def_t *d) {
  if (s->count < d->len)
    return false;
  for (int i = 0; i < d->len; ++i)
    if (s->history[s->count - d->len + i] != d->steps[i])
      return false;
  return true;
}

int combo_match(const combo_def_t *defs, int n, const combo_state_t *s) {
  for (int d = 0; d < n; ++d)
    if (suffix_matches(s, &defs[d]))
      return d;
  return -1;
}
