/**
 * @file game.c
 * @brief Lesson 0xA0: the shared palette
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

#include "game.h"
#include "palette.h"
#include "raylib.h"

// Swatches per row, swatch step and the corner of the grid.
#define COLUMNS 16
#define STEP 44
#define LEFT 48
#define TOP 100
// Where E writes the palette.
#define GPL_PATH "assets/kengine.gpl"

// The palette.
static palette_t p;
// Result of the last export.
static const char *msg = "E writes " GPL_PATH;

/**
 * @brief Export the palette when E goes down
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_E))
    msg = palette_save_gpl(&p, GPL_PATH) ? "written" : "could not write";
}

/**
 * @brief Rectangle of a swatch
 *
 * @param i entry number
 * @return screen rectangle
 */
static Rectangle swatch(int i) {
  return (Rectangle){(float)(LEFT + (i % COLUMNS) * STEP),
                     (float)(TOP + (i / COLUMNS) * STEP), STEP - 4, STEP - 4};
}

/**
 * @brief Draw every swatch with a thin border
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  for (int i = 0; i < palette_count(&p); ++i) {
    DrawRectangleRec(swatch(i), palette_color(&p, i));
    DrawRectangleLinesEx(swatch(i), 1.0f, LIGHTGRAY);
  }
}

/**
 * @brief Swatch under the mouse
 *
 * @param none
 * @return entry number, or -1
 */
static int hovered(void) {
  for (int i = 0; i < palette_count(&p); ++i)
    if (CheckCollisionPointRec(GetMousePosition(), swatch(i)))
      return i;
  return -1;
}

/**
 * @brief Draw the number and value of the swatch under the mouse
 *
 * @param none
 * @return none
 */
static void draw_hovered(void) {
  int i = hovered();
  Color c = palette_color(&p, i);
  if (i >= 0)
    DrawText(TextFormat("%d: %d %d %d, alpha %d", i, c.r, c.g, c.b, c.a), LEFT,
             300, 20, DARKGRAY);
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
  DrawText("Shared Palette", 250, 40, 36, MAROON);
  draw_swatches(), draw_hovered();
  DrawText(msg, LEFT, 360, 20, DARKGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA0: Palette");
  palette_init(&p);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
