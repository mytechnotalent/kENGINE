/**
 * @file ui.c
 * @brief The immediate-mode widgets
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

#include "ui.h"
#include "raylib.h"

void ui_begin(ui_t *ui, Vector2 mouse, bool down, bool pressed) {
  ui->mouse = mouse, ui->down = down, ui->pressed = pressed;
  ui->hot = 0;
}

/**
 * @brief Update hot and active for one widget
 *
 * @param ui state
 * @param id widget id
 * @param rect widget rectangle
 * @return true when the mouse is inside
 */
static bool ui_track(ui_t *ui, int id, Rectangle rect) {
  bool over = CheckCollisionPointRec(ui->mouse, rect);
  if (over)
    ui->hot = id;
  if (over && ui->pressed)
    ui->active = id;
  return over;
}

/**
 * @brief Clamp a value to 0..1
 *
 * @param v value
 * @return clamped value
 */
static float ui_clamp01(float v) {
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

bool ui_button(ui_t *ui, int id, Rectangle rect) {
  bool over = ui_track(ui, id, rect);
  return over && ui->active == id && !ui->down;
}

/**
 * @brief Store the dragged slider position
 *
 * @param ui state
 * @param rect slider rectangle
 * @param value receives the value
 * @return none
 */
static void slider_set(ui_t *ui, Rectangle rect, float *value) {
  *value = ui_clamp01((ui->mouse.x - rect.x) / rect.width);
}

bool ui_slider(ui_t *ui, int id, Rectangle rect, float *value) {
  ui_track(ui, id, rect);
  bool drag = ui->active == id && ui->down;
  if (drag)
    slider_set(ui, rect, value);
  return drag;
}

void ui_end(ui_t *ui) {
  if (!ui->down)
    ui->active = 0;
}
