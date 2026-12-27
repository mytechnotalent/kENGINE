/**
 * @file game.c
 * @brief Two gradients: naive sRGB and linear light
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
#include "color.h"
#include "raylib.h"

// Gradient width and height in pixels.
#define GRAD_W 640
#define GRAD_H 60
// Column width in pixels.
#define STEP 4

/**
 * @brief Draw one black-to-white gradient
 *
 * @param y top in pixels
 * @param linear true for linear-light interpolation
 * @return none
 */
static void draw_gradient(int y, bool linear) {
  for (int x = 0; x < GRAD_W; x += STEP) {
    float t = (float)x / (float)GRAD_W;
    Color c = linear ? color_lerp_linear(BLACK, WHITE, t)
                     : color_lerp_srgb(BLACK, WHITE, t);
    DrawRectangle(80 + x, y, STEP, GRAD_H, c);
  }
}

/**
 * @brief Draw a 50 percent swatch and its value
 *
 * @param x left in pixels
 * @param y top in pixels
 * @param linear true for linear-light interpolation
 * @return none
 */
static void draw_swatch(int x, int y, bool linear) {
  Color c = linear ? color_lerp_linear(BLACK, WHITE, 0.5f)
                   : color_lerp_srgb(BLACK, WHITE, 0.5f);
  DrawRectangle(x, y, 60, 60, c);
  DrawText(TextFormat("%d", c.r), x, y + 70, 16, DARKGRAY);
}

/**
 * @brief Draw a one-pixel checker: half black, half white, half the light
 *
 * @param x left edge
 * @param y top edge
 * @return none
 */
static void draw_checker(int x, int y) {
  DrawRectangle(x, y, 60, 60, BLACK);
  for (int i = 0; i < 60 * 60; ++i)
    if ((i % 60 + i / 60) % 2)
      DrawPixel(x + i % 60, y + i / 60, WHITE);
  DrawText("checker", x, y + 70, 16, DARKGRAY);
}

/**
 * @brief Draw both gradients and both swatches
 *
 * @param none
 * @return none
 */
static void draw_rows(void) {
  draw_gradient(80, false);
  draw_gradient(180, true);
  draw_swatch(80, 280, false);
  draw_swatch(160, 280, true);
  draw_checker(240, 280);
}

/**
 * @brief Label the rows
 *
 * @param none
 * @return none
 */
static void draw_labels(void) {
  DrawText("sRGB lerp", 80, 50, 20, DARKGRAY);
  DrawText("linear lerp", 80, 150, 20, DARKGRAY);
  DrawText("midpoints at 50%, and real half light", 80, 250, 20, DARKGRAY);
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
  draw_rows();
  draw_labels();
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
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x4F: Color Space");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
