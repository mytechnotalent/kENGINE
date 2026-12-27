/**
 * @file game.c
 * @brief Walking a first-person view of a grid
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
#include "raycaster.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Tangent of half the 60 degree field of view.
#define TAN_HALF 0.577350f
// Pixel width of one column.
#define STEP 2
// Player speed in units per second and turn speed.
#define SPEED 4.0f
#define TURN 2.0f
// Maximum ray distance.
#define MAX_DIST 40.0f

// The level: '#' is solid.
static const char *const LEVEL[] = {
    "####################", "#..................#", "#..##..####..##....#",
    "#..................#", "#....#......#......#", "#....#..##..#......#",
    "#.......##.........#", "#..................#", "#..###......###....#",
    "#..................#", "#......####........#", "#..................#",
    "#..................#", "####################",
};
// Grid over the level.
static const mapgrid_t grid = {20, 14, LEVEL};
// Player position and facing.
static Vector2 player = {1.5f, 1.5f};
static Vector2 forward = {1.0f, 0.0f};

/**
 * @brief Move and strafe with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dt) {
  float m = (float)(IsKeyDown(KEY_W) - IsKeyDown(KEY_S)) * SPEED * dt;
  float s = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)) * SPEED * dt;
  Vector2 step = {forward.x * m - forward.y * s, forward.y * m + forward.x * s};
  player = map_slide(&grid, player, step);
}

/**
 * @brief Turn with the arrow keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void turn(float dt) {
  float a = (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * TURN * dt;
  forward = Vector2Rotate(forward, a);
}

/**
 * @brief Read the keys and move
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  move_player(dt);
  turn(dt);
}

/**
 * @brief Shade a wall hit by side and distance
 *
 * @param h hit
 * @return fill color
 */
static Color wall_color(const hit_t *h) {
  Color c = h->side ? (Color){110, 80, 60, 255} : (Color){160, 120, 90, 255};
  float k = 1.0f / (1.0f + h->dist * 0.08f);
  return ColorLerp(BLACK, c, k);
}

/**
 * @brief Draw one screen column
 *
 * @param x column
 * @return none
 */
static void draw_column(int x) {
  float mid = (float)x + STEP / 2.0f;
  Vector2 dir = column_ray(forward, mid, (float)SCREEN_W, TAN_HALF);
  hit_t h = cast_ray(&grid, player, dir, MAX_DIST);
  float hgt = project_size(1.0f, h.dist, (float)SCREEN_W, TAN_HALF);
  DrawRectangle(x, (int)(((float)SCREEN_H - hgt) / 2.0f), STEP, (int)hgt,
                wall_color(&h));
}

/**
 * @brief Draw every column
 *
 * @param none
 * @return none
 */
static void draw_view(void) {
  for (int x = 0; x < SCREEN_W; x += STEP)
    draw_column(x);
}

/**
 * @brief Draw the ceiling, floor and walls
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H / 2, SKYBLUE);
  DrawRectangle(0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2, DARKGRAY);
  draw_view();
}

/**
 * @brief Draw the map and the player in the corner
 *
 * @param none
 * @return none
 */
static void draw_minimap(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid.rows[y][x] == '#')
        DrawRectangle(10 + x * 8, 10 + y * 8, 8, 8, DARKGRAY);
  DrawCircleV((Vector2){10 + player.x * 8, 10 + player.y * 8}, 3, MAROON);
}

/**
 * @brief Draw the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("WASD move   arrows turn   Esc quit", 10, SCREEN_H - 24, 16,
           RAYWHITE);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(BLACK);
  draw_world();
  draw_minimap();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x58: Raycasting");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
