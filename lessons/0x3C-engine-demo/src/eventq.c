/**
 * @file eventq.c
 * @brief The bounded event queue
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

#include "eventq.h"
#include <stddef.h>

void eventq_init(eventq_t *q) {
  q->head = 0;
  q->count = 0;
}

bool eventq_push(eventq_t *q, event_t e) {
  if (q->count >= EVENT_MAX)
    return false;
  q->items[(q->head + q->count) % EVENT_MAX] = e;
  ++q->count;
  return true;
}

bool eventq_pop(eventq_t *q, event_t *out) {
  if (q->count == 0)
    return false;
  *out = q->items[q->head];
  q->head = (q->head + 1) % EVENT_MAX;
  --q->count;
  return true;
}

const event_t *eventq_peek(const eventq_t *q) {
  if (q->count == 0)
    return NULL;
  return &q->items[q->head];
}

int eventq_count(const eventq_t *q) { return q->count; }

void eventq_clear(eventq_t *q) {
  q->head = 0;
  q->count = 0;
}

/**
 * @brief Call one handler when it exists
 *
 * @param handlers handler table
 * @param e event
 * @return none
 */
static void dispatch_one(const event_handler_t *handlers, const event_t *e) {
  if (e->type >= 0 && e->type < EV_TYPES && handlers[e->type])
    handlers[e->type](e);
}

int eventq_dispatch(eventq_t *q, const event_handler_t *handlers) {
  event_t e;
  int n = 0;
  while (eventq_pop(q, &e))
    dispatch_one(handlers, &e), ++n;
  return n;
}
