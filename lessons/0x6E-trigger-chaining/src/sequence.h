/**
 * @file sequence.h
 * @brief Header for timed action sequences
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

#ifndef SEQUENCE_H
#define SEQUENCE_H

#include <stdbool.h>

// Maximum steps in one sequence.
#define SEQ_MAX 8

/**
 * @brief One action and the wait before it
 */
typedef struct {
  int action;  // Action id.
  float delay; // Seconds to wait before running it.
} seq_step_t;

/**
 * @brief A running sequence of actions
 */
typedef struct {
  seq_step_t steps[SEQ_MAX]; // Steps in order.
  int count;                 // Steps added.
  int current;               // Next step.
  float timer;               // Time in the current wait.
  bool running;              // Sequence active.
} sequence_t;

/**
 * @brief Empty the sequence
 *
 * @param s sequence
 * @return none
 */
void seq_init(sequence_t *s);

/**
 * @brief Append a step
 *
 * @param s sequence
 * @param action action id
 * @param delay seconds before it runs, negative becomes zero
 * @return false when full or the action is negative
 */
bool seq_add(sequence_t *s, int action, float delay);

/**
 * @brief Restart the sequence from the first step
 *
 * @param s sequence
 * @return false when it has no steps
 */
bool seq_start(sequence_t *s);

/**
 * @brief Advance the sequence and emit due actions
 *
 * @param s sequence
 * @param dt seconds since the last call
 * @param out receives the action ids
 * @param max capacity of out
 * @return number of actions written
 */
int seq_update(sequence_t *s, float dt, int *out, int max);

/**
 * @brief Whether the sequence is still running
 *
 * @param s sequence
 * @return true while active
 */
bool seq_running(const sequence_t *s);

#endif // SEQUENCE_H
