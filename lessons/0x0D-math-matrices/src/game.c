/**
 * @file game.c
 * @brief Two squares showing why transform order matters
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
#include "mat3.h"
#include "raylib.h"

// Half the square side in pixels.
#define CORNER 24.0f
// Rotation speed in radians per second.
#define ROT_SPEED 1.2f
// Number of corners.
#define CORNERS 4

// Unit square corners, scaled by CORNER.
static const Vector2 corners[CORNERS] = {
    {-CORNER, -CORNER}, {CORNER, -CORNER}, {CORNER, CORNER}, {-CORNER, CORNER}};
// Current rotation in radians.
static float angle;

/**
 * @brief Advance the rotation
 *
 * @param none
 * @return none
 */
static void update(void) { angle += ROT_SPEED * GetFrameTime(); }

/**
 * @brief Compose translation and rotation around the screen center
 *
 * @param m mouse position
 * @param orbit true for R*T, false for T*R
 * @return world matrix
 */
static mat3_t world_matrix(Vector2 m, bool orbit) {
  mat3_t c = mat3_translate(SCREEN_W / 2.0f, SCREEN_H / 2.0f);
  mat3_t t = mat3_translate(m.x - SCREEN_W / 2.0f, m.y - SCREEN_H / 2.0f);
  mat3_t r = mat3_rotate(angle);
  if (orbit)
    return mat3_mul(c, mat3_mul(r, t));
  return mat3_mul(c, mat3_mul(t, r));
}

/**
 * @brief Draw a square transformed by a matrix
 *
 * @param m matrix
 * @param color line color
 * @return none
 */
static void draw_shape(mat3_t m, Color color) {
  Vector2 p[CORNERS];
  for (int i = 0; i < CORNERS; ++i)
    p[i] = mat3_apply(m, corners[i]);
  for (int i = 0; i < CORNERS; ++i)
    DrawLineV(p[i], p[(i + 1) % CORNERS], color);
}

/**
 * @brief Print the matrix rows
 *
 * @param m matrix
 * @return none
 */
static void draw_matrix(mat3_t m) {
  for (int r = 0; r < 3; ++r)
    DrawText(TextFormat("%6.2f %6.2f %6.2f", m.m[r][0], m.m[r][1], m.m[r][2]),
             10, 40 + r * 18, 16, DARKGRAY);
}

/**
 * @brief Explain which square is which
 *
 * @param none
 * @return none
 */
static void draw_labels(void) {
  DrawText("maroon: T*R  spins in place", 10, 100, 16, MAROON);
  DrawText("blue:   R*T  orbits the center", 10, 120, 16, BLUE);
  DrawText("Esc: quit", 10, 140, 16, GRAY);
}

/**
 * @brief Draw the reference square and both compositions
 *
 * @param m mouse position
 * @return none
 */
static void draw_shapes(Vector2 m) {
  draw_shape(mat3_translate(SCREEN_W / 2.0f, SCREEN_H / 2.0f), LIGHTGRAY);
  draw_shape(world_matrix(m, false), MAROON);
  draw_shape(world_matrix(m, true), BLUE);
}

/**
 * @brief Draw the shapes, the matrix and the labels
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  Vector2 m = GetMousePosition();
  mat3_t in_place = world_matrix(m, false);
  draw_shapes(m);
  draw_matrix(in_place);
  draw_labels();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0D: Matrices");
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
