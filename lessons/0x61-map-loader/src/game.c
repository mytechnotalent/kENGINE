/**
 * @file game.c
 * @brief Drawing a loaded Tiled map top-down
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "game.h"
#include "tiledmap.h"
#include "textfile.h"
#include "raylib.h"
#include "raymath.h"

// Map file, relative to the lesson folder.
#define MAP_PATH "assets/sample.json"
// Maximum file size.
#define TEXT_MAX 262144
// Cell size on screen.
#define CELL 40
// Screen row of the top of the map, below the text.
#define TOP 60

// Loaded map and its backing text.
static tiled_map_t map;
static char text[TEXT_MAX];

/**
 * @brief One color channel, brighter for higher floors
 *
 * @param base value at floor 0
 * @param floor floor height
 * @return channel value
 */
static unsigned char shade(float base, float floor) {
  return (unsigned char)Clamp(base + floor * 50.0f, 0.0f, 255.0f);
}

/**
 * @brief Color for a cell from its sector floor
 *
 * @param id sector id
 * @return fill color
 */
static Color cell_color(int id) {
  if (!tiled_defined(&map, id))
    return DARKGRAY;
  float f = map.defs[id].floor;
  return (Color){shade(60, f), shade(100, f), shade(150, f), 255};
}

/**
 * @brief Write the floor and ceiling heights in a cell
 *
 * @param id sector id
 * @param r cell on screen
 * @return none
 */
static void draw_heights(int id, Rectangle r) {
  if (!tiled_defined(&map, id))
    return;
  const sector_def_t *d = &map.defs[id];
  DrawText(TextFormat("%g-%g", d->floor, d->ceil), (int)r.x + 4, (int)r.y + 4,
           10, RAYWHITE);
}

/**
 * @brief Draw one cell with its color, border and heights
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_cell(int x, int y) {
  int id = map.cells[y * map.width + x];
  Rectangle r = {(float)x * CELL, (float)y * CELL + TOP, CELL, CELL};
  DrawRectangleRec(r, cell_color(id));
  DrawRectangleLinesEx(r, 1.0f, Fade(RAYWHITE, 0.3f));
  draw_heights(id, r);
}

/**
 * @brief Draw the sector grid
 *
 * @param none
 * @return none
 */
static void draw_map(void) {
  for (int y = 0; y < map.height; ++y)
    for (int x = 0; x < map.width; ++x)
      draw_cell(x, y);
}

/**
 * @brief Draw things and the spawn
 *
 * @param none
 * @return none
 */
static void draw_things(void) {
  for (int i = 0; i < map.thing_count; ++i)
    DrawCircle(map.things[i].x * CELL + CELL / 2,
               map.things[i].y * CELL + CELL / 2 + TOP, 8.0f, ORANGE);
  if (map.has_spawn)
    DrawCircleLines((int)map.spawn.x * CELL + CELL / 2,
                    (int)map.spawn.y * CELL + CELL / 2 + TOP, 12.0f, RED);
}

/**
 * @brief Pixel position of a point in cells
 *
 * @param p point in cells
 * @return point on screen
 */
static Vector2 to_screen(Vector2 p) {
  return (Vector2){p.x * CELL, p.y * CELL + TOP};
}

/**
 * @brief Draw the linedefs
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  for (int i = 0; i < map.line_count; ++i)
    DrawLineEx(to_screen(map.lines[i].a), to_screen(map.lines[i].b), 4.0f,
               YELLOW);
}

/**
 * @brief Draw the counters and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%dx%d  defs %d  things %d  lines %d  spawn %s",
                      map.width, map.height, map.def_count - 1, map.thing_count,
                      map.line_count, map.has_spawn ? "yes" : "no"),
           10, 10, 16, DARKGRAY);
  DrawText("orange: thing   red ring: spawn   yellow: linedef   Esc quit", 10,
           30, 16, GRAY);
}

/**
 * @brief Draw the loaded map with its things and lines
 *
 * @param none
 * @return none
 */
static void draw_level(void) {
  draw_map();
  draw_things();
  draw_lines();
  draw_hud();
}

/**
 * @brief Say on screen why the map did not load
 *
 * @param none
 * @return none
 */
static void draw_failure(void) {
  DrawText(TextFormat("cannot load %s", MAP_PATH), 10, 10, 20, MAROON);
  DrawText(tiled_error_name(map.error), 10, 40, 20, MAROON);
}

/**
 * @brief Draw the level, or the reason there is none
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  if (map.error == TILED_OK)
    draw_level();
  else
    draw_failure();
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
  draw_result();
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
    draw();
  }
}

/**
 * @brief Read the map file, an unreadable file counts as empty text
 *
 * @param none
 * @return none
 */
static void load_map(void) {
  if (file_read(MAP_PATH, text, sizeof(text)) < 0)
    text[0] = '\0';
  if (!tiled_load(&map, text))
    TraceLog(LOG_ERROR, "%s: %s", MAP_PATH, tiled_error_name(map.error));
}

/**
 * @brief Open the window and load the map
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x61: Map Loader");
  load_map();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
