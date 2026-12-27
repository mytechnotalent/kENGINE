/**
 * @file game.c
 * @brief The Lesson 0xBD demo window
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
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Campaign Content"
// Key help shown at the bottom.
#define KEYS "R read the file again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The campaign.
static campaign_t camp;

/**
 * @brief Build the campaign from the level rows of the content file
 *
 * @param none
 * @return none
 */
static void load(void) {
  content_table_t table;
  load_report_t report;
  content_load_file(&table, CONTENT_PATH, &report);
  campaign_from_table(&camp, &table);
}

/**
 * @brief Read the file again when R is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    load();
}

/**
 * @brief Draw one level with its place in the order
 *
 * @param i level index
 * @return none
 */
static void draw_level(int i) {
  const char *text = TextFormat("%d. %s", i + 1, campaign_get(&camp, i));
  DrawText(text, 40, 90 + i * 24, 20, DARKGRAY);
}

/**
 * @brief Draw the levels in play order and the verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  bool ok = campaign_valid(&camp);
  const char *verdict = ok ? "ready to play" : "not a campaign yet";
  for (int i = 0; i < camp.count; ++i)
    draw_level(i);
  DrawText(verdict, 400, 90, 20, ok ? DARKGREEN : MAROON);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBD");
  load();
  loop();
  CloseWindow();
  return 0;
}
