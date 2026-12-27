/**
 * @file action.h
 * @brief Header for named actions and their key bindings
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

#ifndef ACTION_H
#define ACTION_H

/**
 * @brief One named thing the player can do
 */
typedef enum {
  ACTION_UP,    // Move up.
  ACTION_DOWN,  // Move down.
  ACTION_LEFT,  // Move left.
  ACTION_RIGHT, // Move right.
  ACTION_COUNT, // Number of actions, not an action itself.
} action_t;

/**
 * @brief Restore the default bindings
 *
 * @param none
 * @return none
 */
void action_reset(void);

/**
 * @brief Bind a key to an action
 *
 * @param action action, ignored when out of range
 * @param key raylib key code
 * @return none
 */
void action_bind(action_t action, int key);

/**
 * @brief Key bound to an action
 *
 * @param action action
 * @return raylib key code, or -1 when the action is out of range
 */
int action_key(action_t action);

/**
 * @brief Short display name of an action
 *
 * @param action action
 * @return name, or "?" when the action is out of range
 */
const char *action_label(action_t action);

/**
 * @brief Text to show for a bound key
 *
 * @param key raylib key code
 * @param name name from the system, may be NULL
 * @return name, "space" for the space bar, or "?" when there is no name
 */
const char *action_key_text(int key, const char *name);

#endif // ACTION_H
