/**
 * @file game.c
 * @brief The Lesson 0xB1 demo window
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
#include "validate.h"

// Title shown at the top of the window.
#define TITLE "Content Validation"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Number of sample tables.
#define TABLES 4

// The sample tables: one good, three with one mistake each.
static content_table_t tables[TABLES];
// What each table shows.
static const char *const labels[TABLES] = {"good", "same row twice", "value -5",
                                           "no rows"};

/**
 * @brief Build the sample tables; the bad value is written past content_add
 *
 * @param none
 * @return none
 */
static void build_tables(void) {
  for (int i = 0; i < TABLES; ++i)
    content_init(&tables[i]);
  for (int i = 0; i < 3; ++i)
    content_add(&tables[i], "medkit", CONTENT_ITEM, 25);
  content_add(&tables[1], "medkit", CONTENT_ITEM, 25);
  tables[2].entries[0].value = -5;
}

/**
 * @brief Draw the verdict on one table
 *
 * @param i table index
 * @return none
 */
static void draw_table(int i) {
  validate_result_t r = content_validate(&tables[i]);
  int y = 110 + i * 40;
  DrawText(labels[i], 40, y, 20, DARKGRAY);
  DrawText(r.error, 260, y, 20, r.ok ? DARKGREEN : MAROON);
  DrawText(TextFormat("row %d", r.bad_index), 560, y, 20, GRAY);
}

/**
 * @brief Draw every verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < TABLES; ++i)
    draw_table(i);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xB1");
  build_tables();
  loop();
  CloseWindow();
  return 0;
}
