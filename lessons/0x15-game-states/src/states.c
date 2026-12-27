/**
 * @file states.c
 * @brief The state stack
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

#include "states.h"

void states_init(state_stack_t *s) { s->count = 0, s->fresh = false; }

bool states_push(state_stack_t *s, state_id_t id) {
  if (id < 0 || id >= STATE_COUNT || s->count >= STATES_MAX)
    return false;
  s->ids[s->count++] = id;
  s->fresh = true;
  return true;
}

bool states_pop(state_stack_t *s) {
  if (s->count == 0)
    return false;
  --s->count;
  s->fresh = false;
  return true;
}

int states_top(const state_stack_t *s) {
  if (s->count == 0)
    return -1;
  return (int)s->ids[s->count - 1];
}

int states_entered(state_stack_t *s) {
  if (!s->fresh)
    return -1;
  s->fresh = false;
  return states_top(s);
}

int states_depth(const state_stack_t *s) { return s->count; }
