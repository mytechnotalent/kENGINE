/**
 * @file eventq_test.c
 * @brief Tests for the bounded event queue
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
#include <assert.h>
#include <stddef.h>

// Values recorded by the test handlers.
static int handled[EV_TYPES];
// Last key seen by the handler.
static int last_key;

/**
 * @brief Record a key event
 *
 * @param e event
 * @return none
 */
static void on_key(const event_t *e) {
  ++handled[EV_KEY];
  last_key = e->a;
}

/**
 * @brief Push n numbered tick events
 *
 * @param q queue
 * @param from first number
 * @param n count
 * @return none
 */
static void push_ticks(eventq_t *q, int from, int n) {
  for (int i = 0; i < n; ++i)
    eventq_push(q, (event_t){EV_TICK, from + i, 0, 0, 0});
}

/**
 * @brief Pop n events
 *
 * @param q queue
 * @param n count
 * @return none
 */
static void pop_n(eventq_t *q, int n) {
  event_t e;
  for (int i = 0; i < n; ++i)
    eventq_pop(q, &e);
}

/**
 * @brief A new queue is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  eventq_t q;
  event_t e;
  eventq_init(&q);
  assert(eventq_count(&q) == 0);
  assert(!eventq_pop(&q, &e));
  assert(eventq_peek(&q) == NULL);
}

/**
 * @brief Queue one key and one tick event
 *
 * @param q queue
 * @return none
 */
static void two_events(eventq_t *q) {
  eventq_init(q);
  eventq_push(q, (event_t){EV_KEY, 65, 0, 0, 0});
  eventq_push(q, (event_t){EV_TICK, 7, 0, 0, 0});
}

/**
 * @brief Events come out in the order they went in
 *
 * @param none
 * @return none
 */
static void test_fifo(void) {
  eventq_t q;
  event_t e;
  two_events(&q);
  assert(eventq_pop(&q, &e) && e.type == EV_KEY && e.a == 65);
}

/**
 * @brief The second event follows the first
 *
 * @param none
 * @return none
 */
static void test_fifo_second(void) {
  eventq_t q;
  event_t e;
  two_events(&q);
  eventq_pop(&q, &e);
  assert(eventq_pop(&q, &e) && e.type == EV_TICK && e.a == 7);
}

/**
 * @brief After wrapping, the oldest event is still at the head
 *
 * @param none
 * @return none
 */
static void test_ring_head(void) {
  eventq_t q;
  eventq_init(&q);
  push_ticks(&q, 0, EVENT_MAX);
  pop_n(&q, 3);
  push_ticks(&q, 100, 3);
  assert(eventq_peek(&q)->a == 3);
}

/**
 * @brief Fill, advance and wrap the ring
 *
 * @param q queue
 * @return none
 */
static void wrap_ring(eventq_t *q) {
  eventq_init(q);
  push_ticks(q, 0, EVENT_MAX);
  pop_n(q, 3), push_ticks(q, 100, 3);
}

/**
 * @brief Pop until empty, keeping the last event
 *
 * @param q queue
 * @param e receives the last event
 * @return none
 */
static void drain(eventq_t *q, event_t *e) {
  while (eventq_pop(q, e))
    ;
}

/**
 * @brief After wrapping, the newest event is still at the tail
 *
 * @param none
 * @return none
 */
static void test_ring_tail(void) {
  eventq_t q;
  event_t e;
  wrap_ring(&q);
  drain(&q, &e);
  assert(e.a == 102);
}

/**
 @brief The queue stops at capacity
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  eventq_t q;
  eventq_init(&q);
  for (int i = 0; i < EVENT_MAX; ++i)
    assert(eventq_push(&q, (event_t){EV_NONE, i, 0, 0, 0}));
  assert(!eventq_push(&q, (event_t){EV_NONE, 0, 0, 0, 0}));
}

/**
 * @brief Queue two key events and a click
 *
 * @param q queue
 * @return none
 */
static void three_events(eventq_t *q) {
  eventq_init(q);
  handled[EV_KEY] = 0;
  eventq_push(q, (event_t){EV_KEY, 65, 0, 0, 0});
  eventq_push(q, (event_t){EV_CLICK, 0, 0, 3, 4});
  eventq_push(q, (event_t){EV_KEY, 66, 0, 0, 0});
}

/**
 * @brief Dispatch calls handlers for every event
 *
 * @param none
 * @return none
 */
static void test_dispatch(void) {
  eventq_t q;
  const event_handler_t handlers[EV_TYPES] = {[EV_KEY] = on_key};
  three_events(&q);
  assert(eventq_dispatch(&q, handlers) == 3);
  assert(handled[EV_KEY] == 2 && last_key == 66);
}

/**
 * @brief Dispatch drains the queue
 *
 * @param none
 * @return none
 */
static void test_dispatch_drains(void) {
  eventq_t q;
  const event_handler_t handlers[EV_TYPES] = {[EV_KEY] = on_key};
  three_events(&q);
  eventq_dispatch(&q, handlers);
  assert(eventq_count(&q) == 0);
}

/**
 * @brief Clear drops everything
 *
 * @param none
 * @return none
 */
static void test_clear(void) {
  eventq_t q;
  eventq_init(&q);
  eventq_push(&q, (event_t){EV_KEY, 1, 0, 0, 0});
  eventq_clear(&q);
  assert(eventq_count(&q) == 0);
}

int main(void) {
  test_init(), test_fifo(), test_fifo_second();
  test_ring_head(), test_ring_tail();
  test_full(), test_dispatch(), test_dispatch_drains(), test_clear();
  return 0;
}
