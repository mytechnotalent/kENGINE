/**
 * @file states.h
 * @brief Header for the state stack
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

#ifndef STATES_H
#define STATES_H

#include <stdbool.h>

// Maximum stack depth.
#define STATES_MAX 8

/**
 * @brief Game screens
 */
typedef enum {
  STATE_TITLE, // Title screen.
  STATE_PLAY,  // Playing.
  STATE_PAUSE, // Paused overlay.
  STATE_OVER,  // Game over.
  STATE_COUNT, // Number of states.
} state_id_t;

/**
 * @brief Stack of active states, bottom first
 */
typedef struct {
  state_id_t ids[STATES_MAX]; // States from bottom to top.
  int count;                  // Depth.
  bool fresh;                 // The top was pushed and not yet entered.
} state_stack_t;

/**
 * @brief Empty the stack
 *
 * @param s stack
 * @return none
 */
void states_init(state_stack_t *s);

/**
 * @brief Push a state on top
 *
 * @param s stack
 * @param id state, ignored when out of range
 * @return true when pushed
 */
bool states_push(state_stack_t *s, state_id_t id);

/**
 * @brief Remove the top state
 *
 * @param s stack
 * @return true when something was removed
 */
bool states_pop(state_stack_t *s);

/**
 * @brief State on top
 *
 * @param s stack
 * @return state id, or -1 when the stack is empty
 */
int states_top(const state_stack_t *s);

/**
 * @brief State that was pushed since the last call, reported once
 *
 * @param s stack
 * @return state id to enter, or -1 when nothing new is on top
 */
int states_entered(state_stack_t *s);

/**
 * @brief Depth of the stack
 *
 * @param s stack
 * @return number of states
 */
int states_depth(const state_stack_t *s);

#endif // STATES_H
