/**
 * @file game.c
 * @brief The Lesson 0xAA demo window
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
#include "raylib.h"
#include "schema.h"
#include "schema_read.h"
#include <string.h>

// Title shown at the top of the window.
#define TITLE "Tiled Schema"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Title shown at the top of the window.
#define TITLE "Tiled Schema"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Maps to check, relative to the lesson folder.
static const char *const paths[] = {"assets/maps/dungeon.json",
                                    "assets/maps/broken.json",
                                    "assets/maps/missing.json"};
// Number of maps.
#define MAPS ((int)(sizeof(paths) / sizeof(paths[0])))

// What the schema saw in each map, and whether the file was JSON at all.
static schema_map_t maps[MAPS];
static bool was_read[MAPS];

/**
 * @brief Read every map file
 *
 * @param none
 * @return none
 */
static void load_maps(void) {
  for (int i = 0; i < MAPS; ++i)
    was_read[i] = schema_read_file(&maps[i], paths[i]);
}

/**
 * @brief Draw the size and the counts of one map
 *
 * @param m map
 * @param y top
 * @return none
 */
static void draw_counts(const schema_map_t *m, int y) {
  DrawText(TextFormat("%dx%d tiles of %d px", m->width, m->height, m->tile_w),
           60, y, 16, GRAY);
  DrawText(TextFormat("%d layers, %d sectors", m->layer_count, m->sector_count),
           320, y, 16, GRAY);
}

/**
 * @brief Draw the verdict for one map
 *
 * @param i map index
 * @return none
 */
static void draw_map(int i) {
  const char *err =
      was_read[i] ? schema_error(&maps[i]) : "missing or not JSON";
  Color color = strcmp(err, "ok") == 0 ? DARKGREEN : MAROON;
  DrawText(paths[i], 40, 100 + i * 90, 20, DARKGRAY);
  DrawText(err, 60, 126 + i * 90, 20, color);
  draw_counts(&maps[i], 152 + i * 90);
}

/**
 * @brief Draw every verdict
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < MAPS; ++i)
    draw_map(i);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAA");
  load_maps();
  loop();
  CloseWindow();
  return 0;
}
