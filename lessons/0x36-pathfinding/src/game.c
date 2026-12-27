/**
 * @file game.c
 * @brief Distance heat map and a path to the mouse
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
#include "path.h"
#include "raylib.h"

// Cell size in pixels.
#define CELL 36

// The level: '#' is solid, '.' is walkable.
static const char *const LEVEL[] = {
    "####################", "#..................#", "#.##.#####.###.###.#",
    "#....#.......#.....#", "#.##.#.#####.#.###.#", "#.#..#.....#.#...#.#",
    "#.#.####.#.#.###.#.#", "#...#....#.#.....#.#", "###.#.####.#####.#.#",
    "#.....#..........#.#", "#.###############..#", "####################",
};
// Grid over the level.
static const grid_t grid = {20, 12, LEVEL};
// Distance field from the player.
static field_t field;
// Player cell.
static cell_t player = {1, 1};
// Length of the drawn path.
static int path_len;

/**
 * @brief Whether a cell can be entered
 *
 * @param x column
 * @param y row
 * @return true when inside and walkable
 */
static bool free_cell(int x, int y) {
  if (x < 0 || y < 0 || x >= grid.width || y >= grid.height)
    return false;
  return grid.rows[y][x] != '#';
}

/**
 * @brief Move the player one cell when possible
 *
 * @param dx column step
 * @param dy row step
 * @return none
 */
static void move_player(int dx, int dy) {
  int x = player.x + dx, y = player.y + dy;
  if (free_cell(x, y))
    player = (cell_t){x, y};
}

/**
 * @brief Read the arrow keys and recompute the field
 *
 * @param none
 * @return none
 */
static void update(void) {
  int dx = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  int dy = (int)(IsKeyPressed(KEY_DOWN) - IsKeyPressed(KEY_UP));
  move_player(dx, dy);
  path_field(&field, &grid, player);
}

/**
 * @brief Color for a distance
 *
 * @param d distance, -1 unreachable
 * @return fill color
 */
static Color heat(int d) {
  if (d < 0)
    return RAYWHITE;
  float k = (float)(d % 12) / 12.0f;
  return (Color){(unsigned char)(80.0f + 140.0f * k), 120,
                 (unsigned char)(200.0f - 120.0f * k), 255};
}

/**
 * @brief Draw the distance heat map
 *
 * @param none
 * @return none
 */
static void draw_heat(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      DrawRectangle(x * CELL, y * CELL, CELL, CELL,
                    heat(field.dist[y * grid.width + x]));
}

/**
 * @brief Draw the solid cells
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid.rows[y][x] == '#')
        DrawRectangle(x * CELL, y * CELL, CELL, CELL, DARKGRAY);
}

/**
 * @brief Center of a cell in pixels
 *
 * @param c cell
 * @return center
 */
static Vector2 center(cell_t c) {
  return (Vector2){c.x * CELL + CELL / 2.0f, c.y * CELL + CELL / 2.0f};
}

/**
 * @brief Draw the shortest path from the player to the mouse cell
 *
 * @param none
 * @return none
 */
static void draw_path(void) {
  cell_t path[PATH_MAX];
  Vector2 m = GetMousePosition();
  cell_t goal = {(int)m.x / CELL, (int)m.y / CELL};
  path_len = path_route(&field, goal, path, PATH_MAX);
  for (int i = 1; i < path_len; ++i)
    DrawLineV(center(path[i - 1]), center(path[i]), MAROON);
}

/**
 * @brief Draw the player
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawCircleV(center(player), CELL / 3.0f, MAROON);
}

/**
 * @brief Draw the heat, walls, path and player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_heat();
  draw_walls();
  draw_path();
  draw_player();
}

/**
 * @brief Draw the path length and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawRectangle(0, 0, 320, 28, (Color){0, 0, 0, 120});
  DrawText(TextFormat("path %d   arrows move   Esc quit", path_len), 8, 6, 16,
           WHITE);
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
  draw_scene();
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
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x36: Pathfinding");
  path_field(&field, &grid, player);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
