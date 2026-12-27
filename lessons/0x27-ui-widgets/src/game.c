/**
 * @file game.c
 * @brief A button and a slider drawn and driven every frame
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

#include "game.h"
#include "ui.h"
#include "raylib.h"

// Button rectangle.
static const Rectangle BTN = {40, 80, 160, 40};
// Slider rectangle.
static const Rectangle SLD = {40, 160, 240, 24};

// UI state for this frame.
static ui_t ui;
// Clicks on the button.
static int count;
// Slider value, 0..1.
static float value = 0.5f;

/**
 * @brief Run the widgets for this frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  ui_begin(&ui, GetMousePosition(), IsMouseButtonDown(MOUSE_BUTTON_LEFT),
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT));
  if (ui_button(&ui, 1, BTN))
    ++count;
  ui_slider(&ui, 2, SLD, &value);
  ui_end(&ui);
}

/**
 * @brief Draw the button and its click count
 *
 * @param none
 * @return none
 */
static void draw_button(void) {
  Color c = ui.hot == 1 ? LIGHTGRAY : GRAY;
  DrawRectangleRec(BTN, c);
  DrawRectangleLinesEx(BTN, 2.0f, DARKGRAY);
  DrawText(TextFormat("clicked %d", count), (int)BTN.x + 12, (int)BTN.y + 10,
           20, DARKGRAY);
}

/**
 * @brief Draw the slider and its knob
 *
 * @param none
 * @return none
 */
static void draw_slider(void) {
  DrawRectangleRec(SLD, LIGHTGRAY);
  float knob = SLD.x + value * SLD.width;
  DrawRectangle((int)knob - 4, (int)SLD.y - 4, 8, (int)SLD.height + 8, MAROON);
  DrawRectangleLinesEx(SLD, 1.0f, DARKGRAY);
}

/**
 * @brief Draw the value and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("value %.2f", value), 40, 200, 16, DARKGRAY);
  DrawText("click the button, drag the slider", 40, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_button();
  draw_slider();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x27: Widgets");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
