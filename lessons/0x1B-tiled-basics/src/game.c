/**
 * @file game.c
 * @brief Drawing a Tiled map grid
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
#include "map.h"
#include "raylib.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"

// Loaded map.
static map_t map;
// Whether the last load failed.
static bool failed;

/**
 * @brief Load the map file, keeping the current map when it is broken
 *
 * @param none
 * @return none
 */
static void load(void) { failed = !map_load_file(&map, MAP_PATH); }

/**
 * @brief Color for one sector id
 *
 * @param id sector id
 * @return fill color
 */
static Color tile_color(int id) {
  if (id == 0)
    return (Color){235, 235, 235, 255};
  Color c = (Color){70, 130, 190, 255};
  return Fade(c, 0.4f + 0.6f * (float)(id % 4) / 3.0f);
}

/**
 * @brief Draw one grid cell
 *
 * @param x column
 * @param y row
 * @param cell cell size in pixels
 * @param id sector id
 * @return none
 */
static void draw_cell(int x, int y, int cell, int id) {
  Rectangle r = {(float)(x * cell), 60.0f + (float)(y * cell), (float)cell,
                 (float)cell};
  DrawRectangleRec(r, tile_color(id));
  DrawRectangleLinesEx(r, 1.0f, Fade(LIGHTGRAY, 0.6f));
}

/**
 * @brief Draw every cell of the map
 *
 * @param none
 * @return none
 */
static void draw_grid(void) {
  int cw = SCREEN_W / map.width;
  int ch = (SCREEN_H - 60) / map.height;
  int cell = cw < ch ? cw : ch;
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      draw_cell(x, y, cell, map_tile(&map, x, y));
}

/**
 * @brief Draw the map or an error message
 *
 * @param none
 * @return none
 */
static void draw_content(void) {
  if (map.width <= 0) {
    DrawText("cannot load map", 10, 70, 20, RED);
    return;
  }
  draw_grid();
}

/**
 * @brief Draw the map statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("map: %dx%d   tiles: %d", map.width, map.height, map.count),
      10, 10, 16, DARKGRAY);
  DrawText("R: reload   Esc: quit", 10, 30, 16, GRAY);
  if (failed)
    DrawText("load failed, check " MAP_PATH, 400, 10, 16, RED);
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
  draw_content();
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
    if (IsKeyPressed(KEY_R))
      load();
    draw();
  }
}

/**
 * @brief Load the map and set the frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  load();
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1B: Tiled");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
