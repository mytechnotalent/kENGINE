/**
 * @file game.c
 * @brief A palette swatch browser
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
#include "palette.h"
#include "raylib.h"

// Palette file, relative to the lesson folder.
#define PALETTE_PATH "assets/palette.gpl"
// Swatch columns.
#define COLS 8
// Swatch cell size in pixels.
#define CELL 48
// Used when the palette file is missing.
#define FALLBACK "GIMP Palette\n 0 0 0 black\n255 255 255 white\n"

// Loaded palette.
static palette_t palette;
// Selected index.
static int selected;

/**
 * @brief Draw one swatch and its selection box
 *
 * @param i index
 * @return none
 */
static void draw_swatch(int i) {
  int x = 20 + (i % COLS) * CELL;
  int y = 60 + (i / COLS) * CELL;
  DrawRectangle(x, y, CELL - 8, CELL - 8, palette_at(&palette, i));
  if (i == selected)
    DrawRectangleLinesEx((Rectangle){x - 2, y - 2, CELL - 4, CELL - 4}, 2.0f,
                         MAROON);
}

/**
 * @brief Draw every swatch
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  for (int i = 0; i < palette.count; ++i)
    draw_swatch(i);
}

/**
 * @brief Draw the selected color large with its hex code
 *
 * @param none
 * @return none
 */
static void draw_preview(void) {
  Color c = palette_at(&palette, selected);
  DrawRectangle(500, 120, 200, 200, c);
  DrawRectangleLines(500, 120, 200, 200, DARKGRAY);
  DrawText(TextFormat("#%02X%02X%02X", c.r, c.g, c.b), 500, 330, 20, DARKGRAY);
}

/**
 * @brief Draw the index and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("index: %d / %d", selected, palette.count), 500, 60, 16,
           DARKGRAY);
  DrawText("arrows: select   R: reload   Esc: quit", 500, 370, 16, GRAY);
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
  draw_swatches();
  draw_preview();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Move the selection and reload the palette
 *
 * @param none
 * @return none
 */
static void update(void) {
  int dx = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  int dy = (int)(IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP));
  if (IsKeyPressed(KEY_R))
    palette_load(&palette, PALETTE_PATH);
  selected = palette_wrap(&palette, selected + dx + dy * COLS);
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

/**
 * @brief Load the palette and set the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  if (!palette_load(&palette, PALETTE_PATH))
    palette_parse(&palette, FALLBACK);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1A: Aseprite");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
