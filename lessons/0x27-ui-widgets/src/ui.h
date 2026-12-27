/**
 * @file ui.h
 * @brief Header for the immediate-mode widgets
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

#ifndef UI_H
#define UI_H

#include "raylib.h"
#include <stdbool.h>

/**
 * @brief Immediate-mode UI state for one frame
 */
typedef struct {
  Vector2 mouse; // Mouse position in screen pixels.
  bool down;     // Left button held.
  bool pressed;  // Left button went down this frame.
  int hot;       // Widget under the mouse, 0 for none.
  int active;    // Widget being pressed, 0 for none.
} ui_t;

/**
 * @brief Start a frame with the current input
 *
 * @param ui state
 * @param mouse mouse position
 * @param down left button held
 * @param pressed left button went down this frame
 * @return none
 */
void ui_begin(ui_t *ui, Vector2 mouse, bool down, bool pressed);

/**
 * @brief Standard button
 *
 * Becomes active when pressed inside and reports a click when released
 * inside.
 *
 * @param ui state
 * @param id widget id, nonzero
 * @param rect widget rectangle
 * @return true when clicked this frame
 */
bool ui_button(ui_t *ui, int id, Rectangle rect);

/**
 * @brief Horizontal drag slider
 *
 * @param ui state
 * @param id widget id, nonzero
 * @param rect widget rectangle with positive width
 * @param value in/out value in 0..1
 * @return true while being dragged
 */
bool ui_slider(ui_t *ui, int id, Rectangle rect, float *value);

/**
 * @brief Finish a frame, clearing the pressed widget
 *
 * @param ui state
 * @return none
 */
void ui_end(ui_t *ui);

#endif // UI_H
