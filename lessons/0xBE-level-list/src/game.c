/**
 * @file game.c
 * @brief The Lesson 0xBE demo window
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

#include "campaign.h"
#include "campaign_build.h"
#include "content.h"
#include "content_load.h"
#include "game.h"
#include "levellist.h"
#include "raylib.h"
#include <stddef.h>

// Title shown at the top of the window.
#define TITLE "Level List"
// Key help shown at the bottom.
#define KEYS "Up/Down select  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The campaign and the cursor on it.
static campaign_t camp;
static levellist_t list;

/**
 * @brief Build the campaign from the content file and put the cursor on the
 * first level
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  load_report_t report;
  content_load_file(&table, CONTENT_PATH, &report);
  campaign_from_table(&camp, &table);
  levellist_init(&list, &camp);
}

/**
 * @brief Read the arrow keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_DOWN))
    levellist_next(&list);
  if (IsKeyPressed(KEY_UP))
    levellist_prev(&list);
}

/**
 * @brief Draw one level, marked when it is selected
 *
 * @param i level index
 * @return none
 */
static void draw_level(int i) {
  bool here = i == levellist_index(&list);
  DrawText(here ? ">" : "", 40, 110 + i * 30, 20, MAROON);
  DrawText(campaign_get(&camp, i), 64, 110 + i * 30, 20,
           here ? MAROON : DARKGRAY);
}

/**
 * @brief Draw the list and the selected name
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  const char *name = levellist_selected(&list);
  for (int i = 0; i < camp.count; ++i)
    draw_level(i);
  DrawText(TextFormat("selected: %s", name != NULL ? name : "none"), 40, 360,
           20, DARKBLUE);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBE");
  load();
  loop();
  CloseWindow();
  return 0;
}
