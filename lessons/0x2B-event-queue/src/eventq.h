/**
 * @file eventq.h
 * @brief Header for the bounded event queue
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

#ifndef EVENTQ_H
#define EVENTQ_H

#include <stdbool.h>

// Maximum queued events.
#define EVENT_MAX 64

/**
 * @brief Kinds of event
 */
typedef enum {
  EV_NONE,  // Nothing.
  EV_KEY,   // a is the character code.
  EV_CLICK, // x and y are the click position.
  EV_TICK,  // a is the tick number.
  EV_TYPES, // Number of types.
} event_type_t;

/**
 * @brief One tagged event with a small payload
 */
typedef struct {
  event_type_t type; // Kind.
  int a, b;          // Integer payload.
  float x, y;        // Float payload.
} event_t;

/**
 * @brief A fixed ring of events
 */
typedef struct {
  event_t items[EVENT_MAX]; // Ring slots.
  int head;                 // Oldest event.
  int count;                // Stored events.
} eventq_t;

/**
 * @brief Handler called for one event type
 */
typedef void (*event_handler_t)(const event_t *e);

/**
 * @brief Empty the queue
 *
 * @param q queue
 * @return none
 */
void eventq_init(eventq_t *q);

/**
 * @brief Append an event
 *
 * @param q queue
 * @param e event
 * @return false when the queue is full
 */
bool eventq_push(eventq_t *q, event_t e);

/**
 * @brief Remove the oldest event
 *
 * @param q queue
 * @param out receives the event
 * @return false when empty
 */
bool eventq_pop(eventq_t *q, event_t *out);

/**
 * @brief Oldest event without removing it
 *
 * @param q queue
 * @return event, or NULL when empty
 */
const event_t *eventq_peek(const eventq_t *q);

/**
 * @brief Number of queued events
 *
 * @param q queue
 * @return count
 */
int eventq_count(const eventq_t *q);

/**
 * @brief Drop every event
 *
 * @param q queue
 * @return none
 */
void eventq_clear(eventq_t *q);

/**
 * @brief Pop every event and call its handler
 *
 * @param q queue
 * @param handlers one optional handler per type
 * @return number of events consumed
 */
int eventq_dispatch(eventq_t *q, const event_handler_t *handlers);

#endif // EVENTQ_H
