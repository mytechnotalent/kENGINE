/**
 * @file game.c
 * @brief Comparing all pairs with the spatial hash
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
#include "collide.h"
#include "raylib.h"
#include "raymath.h"

// Points compared at start.
#define DEFAULT_N 800
// Smallest and largest point counts.
#define N_MIN 50
#define N_MAX COLLIDE_MAX
// Radius limits.
#define R_MIN 5.0f
#define R_MAX 100.0f

// The points.
static Vector2 pts[COLLIDE_MAX];
// Current count and radius.
static int n = DEFAULT_N;
static float radius = 30.0f;
// Counts from both methods.
static int brute_total, hash_total;
// Last measured milliseconds.
static float ms_brute, ms_hash;

/**
 * @brief Replace every point with a random one
 *
 * @param none
 * @return none
 */
static void regenerate(void) {
  for (int i = 0; i < COLLIDE_MAX; ++i)
    pts[i] = (Vector2){(float)GetRandomValue(0, SCREEN_W),
                       (float)GetRandomValue(0, SCREEN_H)};
}

/**
 * @brief Time one run of each counter
 *
 * @param none
 * @return none
 */
static void measure(void) {
  double t0 = GetTime();
  brute_total = count_brute(pts, n, radius);
  double t1 = GetTime();
  hash_total = count_hash(pts, n, radius);
  double t2 = GetTime();
  ms_brute = (float)((t1 - t0) * 1000.0), ms_hash = (float)((t2 - t1) * 1000.0);
}

/**
 * @brief Read the count, radius and regenerate keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_R))
    regenerate();
  int d = (int)(IsKeyPressed(KEY_RIGHT) - IsKeyPressed(KEY_LEFT));
  n = (int)Clamp((float)(n + d * 100), (float)N_MIN, (float)N_MAX);
  radius = Clamp(radius + GetMouseWheelMove() * 5.0f, R_MIN, R_MAX);
}

/**
 * @brief Read keys and measure again
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_keys();
  measure();
}

/**
 * @brief Draw every point
 *
 * @param none
 * @return none
 */
static void draw_points(void) {
  for (int i = 0; i < n; ++i)
    DrawCircleV(pts[i], 2.0f, Fade(MAROON, 0.5f));
}

/**
 * @brief Draw one timing bar
 *
 * @param y top
 * @param ms milliseconds
 * @param c color
 * @return none
 */
static void draw_bar(int y, float ms, Color c) {
  DrawRectangle(10, y, (int)fminf(ms * 4.0f, 400.0f), 8, c);
}

/**
 * @brief Draw the three counter lines
 *
 * @param none
 * @return none
 */
static void draw_counts(void) {
  DrawText(TextFormat("n %d   radius %.0f", n, radius), 10, 10, 16, DARKGRAY);
  DrawText(TextFormat("brute %d  %.2f ms", brute_total, ms_brute), 10, 30, 16,
           DARKGRAY);
  DrawText(TextFormat("hash  %d  %.2f ms", hash_total, ms_hash), 10, 50, 16,
           DARKGRAY);
}

/**
 * @brief Draw the counts, the times and the bars
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_counts();
  draw_bar(70, ms_brute, RED);
  draw_bar(82, ms_hash, GREEN);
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
  draw_points();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x3D: Performance");
  regenerate();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
