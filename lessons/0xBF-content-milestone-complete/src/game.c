/**
 * @file game.c
 * @brief The Lesson 0xBF demo window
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
#include "levellist.h"
#include "milestone.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Content Milestone Complete"
// Key help shown at the bottom.
#define KEYS "Up/Down select  R read the files again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The milestone and its verdict.
static content_milestone_t game;
static bool passed;

/**
 * @brief Build everything from the content file
 *
 * @param none
 * @return none
 */
static void load(void) { passed = milestone_load(&game, CONTENT_PATH); }

/**
 * @brief Read the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    load();
  if (IsKeyPressed(KEY_DOWN))
    levellist_next(&game.list);
  if (IsKeyPressed(KEY_UP))
    levellist_prev(&game.list);
}

/**
 * @brief Draw one level, marked when it is selected
 *
 * @param i level index
 * @return none
 */
static void draw_level(int i) {
  const schema_map_t *m = &game.maps[i];
  Color color = i == levellist_index(&game.list) ? MAROON : DARKGRAY;
  DrawText(game.levels[i].name, 40, 100 + i * 30, 20, color);
  DrawText(
      TextFormat("map %dx%d, %d rooms", m->width, m->height, m->sector_count),
      200, 100 + i * 30, 20, GRAY);
}

/**
 * @brief Draw the review and the map count
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  int ok = game.maps_ok, all = game.campaign.count;
  DrawText(TextFormat("rows: %d", game.review.count), 40, 280, 20, DARKGRAY);
  DrawText(TextFormat("maps ok: %d of %d", ok, all), 40, 310, 20, DARKGRAY);
}

/**
 * @brief Draw the verdict
 *
 * @param none
 * @return none
 */
static void draw_verdict(void) {
  const char *text = passed ? "milestone passed" : game.error;
  DrawText(text, 40, 350, 20, passed ? DARKGREEN : MAROON);
}

/**
 * @brief Draw every level and the status
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  int n = passed ? game.campaign.count : 0;
  for (int i = 0; i < n; ++i)
    draw_level(i);
  draw_status();
  draw_verdict();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBF");
  load();
  loop();
  CloseWindow();
  return 0;
}
