/**
 * @file triggers.h
 * @brief Header for the trigger table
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

#ifndef TRIGGERS_H
#define TRIGGERS_H

#include <stdbool.h>

// Maximum triggers.
#define TRIGGER_MAX 8

/**
 * @brief How a trigger fires
 */
typedef enum {
  TRIGGER_USE,   // Player presses a switch.
  TRIGGER_WALK,  // Player walks over the line.
  TRIGGER_SHOOT, // Player shoots it.
  TRIGGER_KINDS, // Number of kinds.
} trigger_kind_t;

/**
 * @brief One trigger line
 */
typedef struct {
  trigger_kind_t kind; // How it fires.
  int tag;             // Sector group it targets.
  int action;          // Action id, 0 opens and 1 lights in the demo.
  bool once;           // Fires once.
  bool fired;          // Already fired.
} trigger_t;

/**
 * @brief A table of triggers
 */
typedef struct {
  trigger_t list[TRIGGER_MAX]; // Triggers.
  int count;                   // Added.
} triggers_t;

/**
 * @brief Empty the table
 *
 * @param t triggers
 * @return none
 */
void triggers_init(triggers_t *t);

/**
 * @brief Add a trigger
 *
 * @param t triggers
 * @param tr trigger
 * @return false on invalid ids or a full table
 */
bool triggers_add(triggers_t *t, trigger_t tr);

/**
 * @brief Fire every matching trigger
 *
 * @param t triggers
 * @param kind what happened
 * @param tag tag of the place it happened
 * @param actions receives the action ids
 * @param max capacity of actions
 * @return number of actions written
 */
int triggers_fire(triggers_t *t, trigger_kind_t kind, int tag, int *actions,
                  int max);

/**
 * @brief Whether the player entered a tagged area since the last call
 *
 * @param last tag of the previous call, updated on every call
 * @param tag tag under the player now, 0 for none
 * @return true on the first call inside a new tag
 */
bool triggers_enter(int *last, int tag);

#endif // TRIGGERS_H
