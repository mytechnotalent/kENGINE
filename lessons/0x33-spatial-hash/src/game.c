/**
 * @file game.c
 * @brief Drawing links between nearby moving dots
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
#include "spatial.h"
#include "raylib.h"
#include <math.h>

// Number of moving points.
#define POINTS 400
// Neighbor radius in pixels.
#define RADIUS 36.0f
// Speed range in pixels per second.
#define SPEED 60.0f

/**
 * @brief One moving point
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
} dot_t;

// Every point.
static dot_t dots[POINTS];
// Hash rebuilt each frame.
static spatial_t grid;
// Scratch for one query.
static int found[POINTS];
// Links drawn this frame.
static int links;

/**
 * @brief Randomize every point
 *
 * @param none
 * @return none
 */
static void reset(void) {
  for (int i = 0; i < POINTS; ++i)
    dots[i] = (dot_t){{(float)GetRandomValue(0, SCREEN_W),
                       (float)GetRandomValue(0, SCREEN_H)},
                      {(float)GetRandomValue(-SPEED, SPEED),
                       (float)GetRandomValue(-SPEED, SPEED)}};
}

/**
 * @brief Move one point and wrap it around the window
 *
 * @param d point
 * @param dt seconds since the last frame
 * @return none
 */
static void update_dot(dot_t *d, float dt) {
  d->pos.x = fmodf(d->pos.x + d->vel.x * dt + SCREEN_W, SCREEN_W);
  d->pos.y = fmodf(d->pos.y + d->vel.y * dt + SCREEN_H, SCREEN_H);
}

/**
 * @brief Refill the hash with every point
 *
 * @param none
 * @return none
 */
static void build_hash(void) {
  spatial_clear(&grid);
  for (int i = 0; i < POINTS; ++i)
    spatial_insert(&grid, i, dots[i].pos);
}

/**
 * @brief Draw links from one point to its later neighbours
 *
 * @param i point index
 * @param n neighbors found
 * @return number of links drawn
 */
static int link_from(int i, int n) {
  int made = 0;
  for (int k = 0; k < n; ++k)
    if (found[k] > i)
      DrawLineV(dots[i].pos, dots[found[k]].pos, LIGHTGRAY), ++made;
  return made;
}

/**
 * @brief Query every point and draw its links
 *
 * @param none
 * @return none
 */
static void draw_links(void) {
  links = 0;
  for (int i = 0; i < POINTS; ++i) {
    int n = spatial_query(&grid, dots[i].pos, RADIUS, found, POINTS);
    links += link_from(i, n);
  }
}

/**
 * @brief Draw every point
 *
 * @param none
 * @return none
 */
static void draw_dots(void) {
  for (int i = 0; i < POINTS; ++i)
    DrawCircleV(dots[i].pos, 2.0f, MAROON);
}

/**
 * @brief Draw the counts and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("points %d   links %d", POINTS, links), 10, 10, 16,
           DARKGRAY);
  DrawText("Esc: quit", 10, 30, 16, GRAY);
}

/**
 * @brief Advance the points and rebuild the hash
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  for (int i = 0; i < POINTS; ++i)
    update_dot(&dots[i], dt);
  build_hash();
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
  draw_links();
  draw_dots();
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

/**
 * @brief Open the window and fill the hash
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x33: Spatial Hash");
  spatial_init(&grid);
  reset();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
