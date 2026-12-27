/**
 * @file combo.h
 * @brief Header for combo input matching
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

#ifndef COMBO_H
#define COMBO_H

#include <stdbool.h>

// Maximum combo definitions.
#define COMBO_MAX 4
// Maximum steps in a combo and in the history.
#define COMBO_LEN 4
// Longest pause between two presses in seconds.
#define COMBO_WINDOW 0.4f

/**
 * @brief One named action sequence
 */
typedef struct {
  int steps[COMBO_LEN]; // Action sequence.
  int len;              // Steps.
  const char *name;     // Display name.
} combo_def_t;

/**
 * @brief Recent actions and the time left to continue
 */
typedef struct {
  int history[COMBO_LEN]; // Recent actions, oldest first.
  float left;             // Seconds left for the next press.
  int count;              // Stored.
} combo_state_t;

/**
 * @brief Empty the history
 *
 * @param s state
 * @return none
 */
void combo_init(combo_state_t *s);

/**
 * @brief Record a press, dropping the oldest when full
 *
 * @param s state
 * @param action action id
 * @return none
 */
void combo_push(combo_state_t *s, int action);

/**
 * @brief Age the window and forget everything when it runs out
 *
 * @param s state
 * @param dt seconds since the last frame
 * @return none
 */
void combo_age(combo_state_t *s, float dt);

/**
 * @brief Find the first combo ending at the newest press
 *
 * @param defs combo definitions
 * @param n count
 * @param s state
 * @return definition index, or -1
 */
int combo_match(const combo_def_t *defs, int n, const combo_state_t *s);

#endif // COMBO_H
