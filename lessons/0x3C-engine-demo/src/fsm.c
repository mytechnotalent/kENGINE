/**
 * @file fsm.c
 * @brief The finite state machine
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

#include "fsm.h"
#include <stddef.h>

void fsm_init(fsm_t *f, int state, void *user) {
  f->count = 0;
  f->state = state;
  f->user = user;
}

bool fsm_add(fsm_t *f, int from, int event, int to, guard_fn guard) {
  if (f->count >= FSM_TRANSITIONS || event < 0 || to < 0 || from < -1)
    return false;
  f->rows[f->count++] = (transition_t){from, event, to, guard};
  return true;
}

int fsm_state(const fsm_t *f) { return f->state; }

void fsm_set_state(fsm_t *f, int state) { f->state = state; }

/**
 * @brief Whether a row applies to the current state and event
 *
 * @param f machine
 * @param r row
 * @param event trigger
 * @return true when it matches and its guard passes
 */
static bool row_matches(const fsm_t *f, const transition_t *r, int event) {
  if (r->event != event || (r->from >= 0 && r->from != f->state))
    return false;
  return r->guard == NULL || r->guard(f->user);
}

bool fsm_fire(fsm_t *f, int event) {
  for (int i = 0; i < f->count; ++i)
    if (row_matches(f, &f->rows[i], event)) {
      f->state = f->rows[i].to;
      return true;
    }
  return false;
}
