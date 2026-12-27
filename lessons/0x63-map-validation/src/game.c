/**
 * @file game.c
 * @brief Drawing a map and its validation report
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "tiledmap.h"
#include "validate.h"
#include "textfile.h"
#include "raylib.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Cell size on screen.
#define CELL 40

// Map and its text.
static tiled_map_t map;
static char text[TEXT_MAX];
// Validation result.
static report_t report;
// Whether the error was injected.
static bool injected;

/**
 * @brief Read, load and validate the map, a missing file counts as empty text
 *
 * @param none
 * @return none
 */
static void load(void) {
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  tiled_load(&map, text);
  injected = false;
  validate_map(&map, &report);
}

/**
 * @brief Reload or inject one error
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_R))
    load();
  if (IsKeyPressed(KEY_X) && !injected && map.width > 0)
    map.cells[0] = 9, injected = true, validate_map(&map, &report);
}

/**
 * @brief Draw the sector grid
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x) {
      int id = map.cells[y * map.width + x];
      Color c = id == 0 ? DARKGRAY : (tiled_defined(&map, id) ? SKYBLUE : RED);
      DrawRectangle(x * CELL, y * CELL, CELL, CELL, c);
    }
}

/**
 * @brief Draw the validation report
 *
 * @param none
 * @return none
 */
static void draw_report(void) {
  Color c = report_ok(&report) ? DARKGREEN : RED;
  DrawText(report_ok(&report) ? "map ok" : "map has issues", 10, 10, 20, c);
  for (int i = 0; i < report.count; ++i)
    DrawText(TextFormat("%s at %d,%d", issue_name(report.list[i].kind),
                        report.list[i].x, report.list[i].y),
             10, 40 + i * 18, 16, DARKGRAY);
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
  draw_map();
  draw_report();
  DrawText("X: inject error  R: reload  Esc quit", 10, SCREEN_H - 24, 16, GRAY);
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
    update_keys();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x63: Validation");
  load();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
