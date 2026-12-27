/**
 * @file game.c
 * @brief The Lesson 0xB0 demo window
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

#include "content.h"
#include "game.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Table"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// The content table.
static content_table_t table;

/**
 * @brief Add the rows; from Lesson 0xB2 on they come from a file
 *
 * @param none
 * @return none
 */
static void build_table(void) {
  content_init(&table);
  content_add(&table, "medkit", CONTENT_ITEM, 25);
  content_add(&table, "imp", CONTENT_ENEMY, 30);
  content_add(&table, "pistol", CONTENT_WEAPON, 12);
  content_add(&table, "brute", CONTENT_ENEMY, 90);
}

/**
 * @brief Draw one row
 *
 * @param i row index
 * @return none
 */
static void draw_row(int i) {
  const content_entry_t *e = content_get(&table, i);
  int y = 90 + i * 26;
  DrawText(content_kind_name(e->kind), 40, y, 20, MAROON);
  DrawText(e->name, 180, y, 20, DARKGRAY);
  DrawText(TextFormat("%d", e->value), 360, y, 20, DARKGRAY);
}

/**
 * @brief Draw every row and the enemy count
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < table.count; ++i)
    draw_row(i);
  int enemies = content_count_kind(&table, CONTENT_ENEMY);
  DrawText(TextFormat("enemies: %d", enemies), 40, 320, 20, DARKGRAY);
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
  DrawText(TITLE, 40, 24, 36, MAROON);
  draw_body();
  DrawText(KEYS, 40, 416, 16, GRAY);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB0");
  build_table();
  loop();
  CloseWindow();
  return 0;
}
