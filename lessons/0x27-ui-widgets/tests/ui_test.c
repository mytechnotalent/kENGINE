/**
 * @file ui_test.c
 * @brief Tests for the immediate-mode widgets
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
#include <assert.h>

// Button used by every button case.
static const Rectangle BTN = {10, 10, 100, 20};
// Slider used by every slider case.
static const Rectangle SLD = {10, 100, 200, 20};

/**
 * @brief Begin sets the input and clears hot
 *
 * @param none
 * @return none
 */
static void test_begin(void) {
  ui_t ui = {0};
  ui_begin(&ui, (Vector2){5, 6}, true, true);
  assert(ui.mouse.x == 5 && ui.mouse.y == 6);
  assert(ui.down && ui.pressed && ui.hot == 0);
}

/**
 * @brief Press at the button, then release there
 *
 * @param ui ui context
 * @return none
 */
static void press_release(ui_t *ui) {
  ui_begin(ui, (Vector2){20, 15}, true, true);
  assert(!ui_button(ui, 1, BTN));
  ui_begin(ui, (Vector2){20, 15}, false, false);
}

/**
 * @brief Pressing then releasing inside clicks once
 *
 * @param none
 * @return none
 */
static void test_click(void) {
  ui_t ui = {0};
  press_release(&ui);
  assert(ui_button(&ui, 1, BTN));
  ui_end(&ui);
  assert(ui.active == 0);
}

/**
 * @brief Releasing outside does not click
 *
 * @param none
 * @return none
 */
static void test_release_outside(void) {
  ui_t ui = {0};
  ui_begin(&ui, (Vector2){20, 15}, true, true);
  ui_button(&ui, 1, BTN);
  ui_begin(&ui, (Vector2){500, 15}, false, false);
  assert(!ui_button(&ui, 1, BTN));
}

/**
 * @brief Only the hovered widget is hot
 *
 * @param none
 * @return none
 */
static void test_hot(void) {
  ui_t ui = {0};
  ui_begin(&ui, (Vector2){20, 15}, false, false);
  ui_button(&ui, 1, BTN);
  ui_button(&ui, 2, (Rectangle){200, 200, 10, 10});
  assert(ui.hot == 1);
}

/**
 * @brief Dragging the slider sets its value
 *
 * @param none
 * @return none
 */
static void test_slider_drag(void) {
  ui_t ui = {0};
  float v = 0.0f;
  ui_begin(&ui, (Vector2){110, 110}, true, true);
  assert(ui_slider(&ui, 3, SLD, &v) && v == 0.5f);
}

/**
 * @brief The value clamps inside 0..1 while dragging
 *
 * @param none
 * @return none
 */
static void test_slider_clamp(void) {
  ui_t ui = {0};
  float v = 0.0f;
  ui.active = 3, ui.down = true, ui.mouse = (Vector2){500, 110};
  ui_slider(&ui, 3, SLD, &v);
  assert(v == 1.0f);
}

/**
 * @brief A slider does not move when the drag started elsewhere
 *
 * @param none
 * @return none
 */
static void test_slider_idle(void) {
  ui_t ui = {0};
  float v = 0.25f;
  ui_begin(&ui, (Vector2){110, 110}, true, false);
  assert(!ui_slider(&ui, 3, SLD, &v));
  assert(v == 0.25f);
}

int main(void) {
  test_begin(), test_click();
  test_release_outside(), test_hot();
  test_slider_drag(), test_slider_clamp(), test_slider_idle();
  return 0;
}
