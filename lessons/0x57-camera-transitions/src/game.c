/**
 * @file game.c
 * @brief Cycling through camera shots with eased blends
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
#include "shot.h"
#include "raylib.h"
#include <math.h>

// Rotation speed of the cube in radians per second.
#define SPIN 1.2f

// Shots and transition.
static cut_t cut;
// Cube angle.
static float angle;

/**
 * @brief Advance the transition and read the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  cut_update(&cut, GetFrameTime());
  angle += SPIN * GetFrameTime();
  if (IsKeyPressed(KEY_SPACE))
    cut_to(&cut, (cut.to + 1) % cut.count);
  if (IsKeyPressed(KEY_R))
    cut.from = cut.to = 0, cut.active = false;
}

/**
 * @brief Draw the cubes and the grid
 *
 * @param none
 * @return none
 */
static void draw_cubes(void) {
  DrawGrid(20, 1.0f);
  DrawCube((Vector3){0, 1, 0}, 2, 2, 2, MAROON);
  DrawCubeWires((Vector3){0, 1, 0}, 2, 2, 2, DARKGRAY);
  DrawCube((Vector3){cosf(angle) * 4.0f, 1.0f, sinf(angle) * 4.0f}, 1, 1, 1,
           BLUE);
}

/**
 * @brief Draw the scene from the sampled camera
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  shot_t s = cut_sample(&cut);
  Camera3D view = {s.pos, s.target, {0, 1, 0}, s.fov, CAMERA_PERSPECTIVE};
  BeginMode3D(view);
  draw_cubes();
  EndMode3D();
}

/**
 * @brief Draw the transition state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("shot %d -> %d  %s", cut.from, cut.to,
                      cut.active ? "blending" : "idle"),
           10, 10, 16, DARKGRAY);
  DrawText("Space: next shot  R: reset  Esc quit", 10, 30, 16, GRAY);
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
  draw_world();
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
 * @brief Create the shots and start the loop
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  cut_init(&cut);
  cut_add(&cut, (shot_t){{0, 3, 12}, {0, 1, 0}, 60, 1.5f});
  cut_add(&cut, (shot_t){{5, 2, 5}, {0, 1, 0}, 45, 1.5f});
  cut_add(&cut, (shot_t){{0, 10, 1}, {0, 0, 0}, 70, 1.5f});
  cut_add(&cut, (shot_t){{-6, 2, 6}, {0, 1, 0}, 50, 1.5f});
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x57: Camera Transitions");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
