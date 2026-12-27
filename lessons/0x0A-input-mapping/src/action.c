/**
 * @file action.c
 * @brief Named actions and their key bindings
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

#include "action.h"
#include "raylib.h"
#include <stddef.h>

// Key bound to each action.
static int bindings[ACTION_COUNT];

void action_reset(void) {
  static const int defaults[ACTION_COUNT] = {KEY_W, KEY_S, KEY_A, KEY_D};
  for (int i = 0; i < ACTION_COUNT; ++i)
    bindings[i] = defaults[i];
}

void action_bind(action_t action, int key) {
  if (action < 0 || action >= ACTION_COUNT)
    return;
  bindings[action] = key;
}

int action_key(action_t action) {
  if (action < 0 || action >= ACTION_COUNT)
    return -1;
  return bindings[action];
}

const char *action_label(action_t action) {
  static const char *labels[ACTION_COUNT] = {"up", "down", "left", "right"};
  if (action < 0 || action >= ACTION_COUNT)
    return "?";
  return labels[action];
}

const char *action_key_text(int key, const char *name) {
  if (key == KEY_SPACE)
    return "space";
  return name != NULL && name[0] != '\0' ? name : "?";
}
