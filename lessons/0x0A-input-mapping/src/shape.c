/**
 * @file shape.c
 * @brief Player and action-list drawing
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

#include "shape.h"
#include "raylib.h"

void shape_player(Vector2 pos, float size, Color color) {
  Rectangle r = {pos.x - size / 2.0f, pos.y - size / 2.0f, size, size};
  DrawRectangleRec(r, color);
  DrawRectangleLinesEx(r, 2.0f, DARKGRAY);
}

/**
 * @brief Draw one action row
 *
 * @param action row action
 * @param selected highlighted action
 * @return none
 */
static void draw_action(action_t action, action_t selected) {
  Color c = (action == selected) ? MAROON : DARKGRAY;
  const char *label = action_label(action);
  int code = action_key(action);
  const char *key = action_key_text(code, GetKeyName(code));
  DrawText(TextFormat("%s: %s", label, key), 10, 40 + (int)action * 20, 16, c);
}

void shape_actions(action_t selected, bool waiting) {
  for (int i = 0; i < ACTION_COUNT; ++i)
    draw_action((action_t)i, selected);
  if (waiting)
    DrawText("press a key", 10, 40 + ACTION_COUNT * 20, 16, MAROON);
}
