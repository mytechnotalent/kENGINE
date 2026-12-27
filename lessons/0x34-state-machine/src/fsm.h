/**
 * @file fsm.h
 * @brief Header for the finite state machine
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

#ifndef FSM_H
#define FSM_H

#include <stdbool.h>

// Maximum transitions in one machine.
#define FSM_TRANSITIONS 16

/**
 * @brief Guard deciding whether a transition may run
 */
typedef bool (*guard_fn)(void *user);

/**
 * @brief One transition row
 */
typedef struct {
  int from;       // Source state, -1 matches any.
  int event;      // Trigger.
  int to;         // Destination.
  guard_fn guard; // Optional extra condition.
} transition_t;

/**
 * @brief A state machine with a transition table
 */
typedef struct {
  transition_t rows[FSM_TRANSITIONS]; // Rows in priority order.
  int count;                          // Rows used.
  int state;                          // Current state.
  void *user;                         // Passed to guards.
} fsm_t;

/**
 * @brief Start an empty machine in one state
 *
 * @param f machine
 * @param state initial state
 * @param user context for guards
 * @return none
 */
void fsm_init(fsm_t *f, int state, void *user);

/**
 * @brief Add a transition row
 *
 * @param f machine
 * @param from source state, -1 for any
 * @param event trigger
 * @param to destination
 * @param guard optional guard
 * @return false when the table is full or an id is negative
 */
bool fsm_add(fsm_t *f, int from, int event, int to, guard_fn guard);

/**
 * @brief Current state
 *
 * @param f machine
 * @return state
 */
int fsm_state(const fsm_t *f);

/**
 * @brief Jump directly to a state, ignoring the table
 *
 * @param f machine
 * @param state new state
 * @return none
 */
void fsm_set_state(fsm_t *f, int state);

/**
 * @brief Run the first matching transition
 *
 * @param f machine
 * @param event trigger
 * @return true when a transition fired
 */
bool fsm_fire(fsm_t *f, int event);

#endif // FSM_H
