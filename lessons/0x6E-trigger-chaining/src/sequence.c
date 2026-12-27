/**
 * @file sequence.c
 * @brief Timed action sequences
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

#include "sequence.h"

void seq_init(sequence_t *s) {
  s->count = 0;
  s->running = false;
}

bool seq_add(sequence_t *s, int action, float delay) {
  if (s->count >= SEQ_MAX || action < 0)
    return false;
  s->steps[s->count++] = (seq_step_t){action, delay < 0.0f ? 0.0f : delay};
  return true;
}

bool seq_start(sequence_t *s) {
  if (s->count == 0)
    return false;
  s->current = 0, s->timer = 0.0f, s->running = true;
  return true;
}

/**
 * @brief Whether the current step's wait has elapsed
 *
 * @param s sequence
 * @return true when due
 */
static bool due(const sequence_t *s) {
  return s->timer >= s->steps[s->current].delay;
}

/**
 * @brief Emit the current step and advance
 *
 * @param s sequence
 * @param out action output
 * @param n current output count
 * @return none
 */
static void run_step(sequence_t *s, int *out, int n) {
  s->timer -= s->steps[s->current].delay;
  out[n] = s->steps[s->current].action;
  ++s->current;
  s->running = s->current < s->count;
}

/**
 * @brief Emit every due step up to a limit
 *
 * @param s sequence
 * @param out action output
 * @param max capacity
 * @return number emitted
 */
static int emit_all(sequence_t *s, int *out, int max) {
  int n = 0;
  while (s->running && n < max && due(s))
    run_step(s, out, n), ++n;
  return n;
}

int seq_update(sequence_t *s, float dt, int *out, int max) {
  if (!s->running)
    return 0;
  s->timer += dt;
  return emit_all(s, out, max);
}

bool seq_running(const sequence_t *s) { return s->running; }
