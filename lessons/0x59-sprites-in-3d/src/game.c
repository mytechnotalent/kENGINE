/**
 * @file game.c
 * @brief Billboards depth-clipped against a raycast room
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
#include "bsprites.h"
#include "raycaster.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Player speed and turn speed.
#define SPEED 4.0f
#define TURN 2.0f
// Maximum ray distance.
#define MAX_DIST 40.0f
// Billboards in the world.
#define BILL_COUNT 12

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
// Wall distance per column.
static float depth[SCREEN_W];
// Billboards.
static billboard_t billboards[BILL_COUNT];
// Billboard colors.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

/**
 * @brief A random open cell position
 *
 * @param none
 * @return position
 */
static Vector2 free_pos(void) {
  Vector2 p;
  do
    p = (Vector2){(float)GetRandomValue(1, 18) + 0.5f,
                  (float)GetRandomValue(1, 12) + 0.5f};
  while (map_blocked(&grid, p));
  return p;
}

/**
 * @brief Place billboards in open cells
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < BILL_COUNT; ++i)
    billboards[i] = (billboard_t){free_pos(), 0.8f, 0.0f, COLORS[i % 4]};
}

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
  Color c = h->side ? (Color){90, 65, 50, 255} : (Color){140, 105, 80, 255};
  return ColorLerp(BLACK, c, 1.0f / (1.0f + h->dist * 0.08f));
}

/**
 * @brief Draw a column and record its wall depth
 *
 * @param x column
 * @param hgt column height
 * @param perp perpendicular distance
 * @param c color
 * @return none
 */
static void blit(int x, float hgt, float perp, Color c) {
  depth[x] = perp;
  DrawRectangle(x, (int)(((float)SCREEN_H - hgt) / 2.0f), 1, (int)hgt, c);
}

/**
 * @brief Cast and draw one column
 *
 * @param x column
 * @return none
 */
static void draw_column(int x) {
  float mid = (float)x + 0.5f;
  Vector2 dir = column_ray(forward, mid, (float)SCREEN_W, FOV_TAN);
  hit_t h = cast_ray(&grid, player, dir, MAX_DIST);
  float hgt = project_size(1.0f, h.dist, (float)SCREEN_W, FOV_TAN);
  blit(x, hgt, h.dist, wall_color(&h));
}

/**
 * @brief Draw every column
 *
 * @param none
 * @return none
 */
static void draw_view(void) {
  for (int x = 0; x < SCREEN_W; ++x)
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
 * @brief Shade a sprite by distance
 *
 * @param c color
 * @param dist distance
 * @return shaded color
 */
static Color shade(Color c, float dist) {
  float k = 1.0f / (1.0f + dist * 0.1f);
  return ColorLerp(BLACK, c, k);
}

/**
 * @brief Draw one column of a sprite disc
 *
 * @param x column
 * @param p projection
 * @param c color
 * @return none
 */
static void draw_col(int x, const projected_t *p, Color c) {
  float half = p->height * 0.5f;
  float dx = ((float)x - p->x) / half;
  float hh = half * sqrtf(fmaxf(0.0f, 1.0f - dx * dx));
  DrawRectangle(x, (int)(p->y - hh), 1, (int)(2.0f * hh), c);
}

/**
 * @brief Draw the columns of a projected sprite
 *
 * @param p projection
 * @param c color
 * @return none
 */
static void draw_span(const projected_t *p, Color c) {
  for (int x = (int)(p->x - p->height / 2); x <= (int)(p->x + p->height / 2);
       ++x)
    if (x >= 0 && x < SCREEN_W && column_visible(depth, x, p->dist))
      draw_col(x, p, c);
}

/**
 * @brief Project and draw one billboard
 *
 * @param b billboard
 * @return none
 */
static void draw_sprite(const billboard_t *b) {
  projected_t p = project_billboard(b->pos, player, forward, b->size,
                                    (float)SCREEN_W, (float)SCREEN_H);
  if (p.visible)
    draw_span(&p, shade(b->color, p.dist));
}

/**
 * @brief Sort and draw every billboard
 *
 * @param none
 * @return none
 */
static void draw_sprites(void) {
  sort_billboards(billboards, BILL_COUNT, player, forward);
  for (int i = 0; i < BILL_COUNT; ++i)
    draw_sprite(&billboards[i]);
}

/**
 * @brief Draw a map position as a minimap dot
 *
 * @param p position
 * @param r radius
 * @param c color
 * @return none
 */
static void dot(Vector2 p, float r, Color c) {
  DrawCircleV((Vector2){10 + p.x * 8, 10 + p.y * 8}, r, c);
}

/**
 * @brief Draw the walls on the minimap
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid.rows[y][x] == '#')
        DrawRectangle(10 + x * 8, 10 + y * 8, 8, 8, DARKGRAY);
}

/**
 * @brief Draw the map, the player and the billboards
 *
 * @param none
 * @return none
 */
static void draw_minimap(void) {
  draw_walls();
  dot(player, 3, MAROON);
  for (int i = 0; i < BILL_COUNT; ++i)
    dot(billboards[i].pos, 2, billboards[i].color);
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
 * @brief Draw the world, the sprites and the minimap
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_world();
  draw_sprites();
  draw_minimap();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x59: Sprites in 3D");
  spawn();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
