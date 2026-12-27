/**
 * @file game.c
 * @brief Browsing and tinting the shared palette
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
#define CELL 34
// Tint strength for the damage flash.
#define TINT_AMOUNT 0.6f
// Art size in cells.
#define ART_W 8
#define ART_H 8
// Art cell size in pixels.
#define ART_CELL 24

// 8x8 test art, each digit is a palette index.
static const char *ART[ART_H] = {"00111100", "01222210", "12333321",
                                 "12344321", "12344321", "12333321",
                                 "01222210", "00111100"};
// Palette as loaded from disk.
static palette_t base;
// Palette being shown.
static palette_t shown;
// Selected swatch.
static int selected;
// Damage tint on.
static bool tint;

/**
 * @brief Restore the shown palette from the loaded one
 *
 * @param none
 * @return none
 */
static void palette_reset(void) {
  palette_copy(&shown, &base);
  tint = false;
}

/**
 * @brief Rebuild the shown palette with or without the tint
 *
 * @param none
 * @return none
 */
static void palette_apply(void) {
  palette_copy(&shown, &base);
  if (tint)
    palette_tint(&shown, RED, TINT_AMOUNT);
}

/**
 * @brief Draw one swatch and its selection box
 *
 * @param i index
 * @return none
 */
static void draw_swatch(int i) {
  int x = 20 + (i % COLS) * CELL;
  int y = 60 + (i / COLS) * CELL;
  DrawRectangle(x, y, CELL - 6, CELL - 6, palette_at(&shown, i));
  if (i == selected)
    DrawRectangleLinesEx((Rectangle){x - 2, y - 2, CELL - 2, CELL - 2}, 2.0f,
                         MAROON);
}

/**
 * @brief Draw every swatch
 *
 * @param none
 * @return none
 */
static void draw_swatches(void) {
  for (int i = 0; i < shown.count; ++i)
    draw_swatch(i);
}

/**
 * @brief Rectangle of one art cell
 *
 * @param x column
 * @param y row
 * @return rectangle
 */
static Rectangle cell_rect(int x, int y) {
  return (Rectangle){520.0f + x * ART_CELL, 100.0f + y * ART_CELL, ART_CELL,
                     ART_CELL};
}

/**
 * @brief Draw the indexed test art through the shown palette
 *
 * @param none
 * @return none
 */
static void draw_art(void) {
  for (int y = 0; y < ART_H; ++y)
    for (int x = 0; x < ART_W; ++x)
      DrawRectangleRec(cell_rect(x, y), palette_at(&shown, ART[y][x] - '0'));
}

/**
 * @brief Move the swatch selection
 *
 * @param none
 * @return none
 */
static void update_select(void) {
  int dx = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  int dy = (int)(IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP));
  if ((dx != 0 || dy != 0) && shown.count > 0)
    selected = (selected + dx + dy * COLS + shown.count) % shown.count;
}

/**
 * @brief Handle the tint, reset and swap keys
 *
 * @param none
 * @return none
 */
static void update_actions(void) {
  if (IsKeyPressed(KEY_T))
    tint = !tint, palette_apply();
  if (IsKeyPressed(KEY_R))
    palette_reset();
  if (IsKeyPressed(KEY_X))
    palette_swap(&shown, selected, 0);
}

/**
 * @brief Handle every key
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_select();
  update_actions();
}

/**
 * @brief Draw the index, the hex code and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Color c = palette_at(&shown, selected);
  DrawText(TextFormat("index %d  #%02X%02X%02X  colors %d", selected, c.r, c.g,
                      c.b, shown.count),
           10, 10, 16, DARKGRAY);
  DrawText("arrows: select  T: tint  X: swap  R: reset  Esc: quit", 10, 400, 16,
           GRAY);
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
  draw_art();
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

/**
 * @brief Open the window and load the palette
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x23: Palette");
  if (!palette_load(&base, PALETTE_PATH))
    palette_parse(&base, "GIMP Palette\n 0 0 0 black\n255 255 255 white\n");
  palette_copy(&shown, &base);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
