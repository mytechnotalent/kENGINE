/**
 * @file game.c
 * @brief The Lesson 0xBA demo window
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
#include "content_load.h"
#include "game.h"
#include "level_def.h"
#include "level_map.h"
#include "raylib.h"
#include "schema.h"
#include "validate.h"
#include <string.h>

// Title shown at the top of the window.
#define TITLE "Add a Level"
// Key help shown at the bottom.
#define KEYS "R read the files again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// Levels from the file, their maps and the verdict on each map.
static level_def_t defs[CONTENT_MAX];
static schema_map_t maps[CONTENT_MAX];
static const char *verdicts[CONTENT_MAX];
static int count;
static const char *status;

/**
 * @brief Read the content file into a table
 *
 * @param table receives the rows
 * @return true when the file is good
 */
static bool read_table(content_table_t *table) {
  load_report_t report;
  bool good = content_load_file(table, CONTENT_PATH, &report);
  status = good ? content_validate(table).error : "bad or missing file";
  return good;
}

/**
 * @brief Take the levels from the file and check the map of each one
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  bool good = read_table(&table);
  count = good ? level_defs_from(&table, defs, CONTENT_MAX) : 0;
  for (int i = 0; i < count; ++i)
    verdicts[i] = level_map_check(&defs[i], &maps[i]);
}

/**
 * @brief Read everything again when R is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    load();
}

/**
 * @brief Draw one level
 *
 * @param i level index
 * @return none
 */
static void draw_level(int i) {
  int y = 100 + i * 60, w = maps[i].width, h = maps[i].height;
  bool ok = strcmp(verdicts[i], "ok") == 0;
  DrawText(defs[i].name, 40, y, 20, DARKGRAY);
  DrawText(TextFormat("%d rooms", defs[i].rooms), 180, y, 20, DARKGRAY);
  DrawText(TextFormat("map %dx%d", w, h), 320, y, 20, GRAY);
  DrawText(verdicts[i], 60, y + 26, 20, ok ? DARKGREEN : MAROON);
}

/**
 * @brief Draw every level and the file status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < count; ++i)
    draw_level(i);
  DrawText(status, 40, 360, 20, count > 0 ? DARKGREEN : MAROON);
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
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBA");
  load();
  loop();
  CloseWindow();
  return 0;
}
