/**
 * @file game.c
 * @brief The Lesson 0xAB demo window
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
#include "meta_load.h"
#include "metadata.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Map Metadata"
// Key help shown at the bottom.
#define KEYS "Esc quit"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/maps/dungeon.json"

// The metadata, and whether the file was read.
static map_meta_t meta;
static bool loaded;

/**
 * @brief Read the metadata from the map file
 *
 * @param none
 * @return none
 */
static void load(void) { loaded = meta_load(&meta, MAP_PATH); }

/**
 * @brief Draw one line
 *
 * @param label label
 * @param value value
 * @param y top
 * @return none
 */
static void draw_line(const char *label, const char *value, int y) {
  DrawText(label, 40, y, 20, DARKGRAY);
  DrawText(value, 200, y, 20, MAROON);
}

/**
 * @brief Draw the fields
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  draw_line("file:", loaded ? MAP_PATH : "could not read the map", 110);
  draw_line("name:", meta.name, 150);
  draw_line("author:", meta.author, 180);
  draw_line("version:", TextFormat("%d", meta.version), 210);
  draw_line("par time:", TextFormat("%d s", meta.par_time), 240);
  draw_line("status:", meta_error(&meta), 280);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xAB");
  load();
  loop();
  CloseWindow();
  return 0;
}
