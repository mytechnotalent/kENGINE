/**
 * @file game.c
 * @brief Debug primitives around a moving cube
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
#include "camera3d.h"
#include "ddraw.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Cube size in world units.
#define CUBE 2.0f
// Camera movement speed.
#define SPEED 6.0f
// Camera turn speed.
#define TURN_SPEED 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// The camera.
static cam_t cam;
// Current raylib camera.
static Camera3D view;
// Debug queue.
static ddraw_t debug;
// Cube center.
static Vector3 cube = {0, 1, -6};
// Animation phase.
static float phase;

/**
 * @brief One key pair as -1, 0 or 1
 *
 * @param pos key for the positive direction
 * @param neg key for the negative direction
 * @return axis value
 */
static float axis(int pos, int neg) {
  return (float)IsKeyDown(pos) - (float)IsKeyDown(neg);
}

/**
 * @brief Turn and move the camera
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN_SPEED * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Move the cube on a slow lissajous path
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_cube(float dt) {
  phase += dt;
  cube.x = sinf(phase * 0.8f) * 4.0f;
  cube.y = 1.0f + sinf(phase * 1.3f) * 0.5f;
}

/**
 * @brief Advance everything for one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  update_cube(dt);
  view = cam_view(&cam, FOVY);
  if (IsKeyPressed(KEY_F1))
    debug.enabled = !debug.enabled;
}

/**
 * @brief Queue the debug primitives for this frame
 *
 * @param none
 * @return none
 */
static void fill_debug(void) {
  ddraw_clear(&debug);
  ddraw_box(&debug, cube, (Vector3){CUBE, CUBE, CUBE}, MAROON);
  ddraw_line(&debug, cube, (Vector3){0, 0, 0}, BLUE);
  ddraw_sphere(&debug, Vector3Add(cube, (Vector3){0, 1.5f, 0}), 0.5f, GREEN);
  ddraw_text(&debug, Vector3Add(cube, (Vector3){0, 1.2f, 0}), "cube", DARKGRAY);
}

/**
 * @brief Draw the 3D scene and the debug wires
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(view);
  DrawGrid(40, 1.0f);
  DrawCubeV(cube, (Vector3){CUBE, CUBE, CUBE}, LIGHTGRAY);
  ddraw_render3d(&debug);
  EndMode3D();
}

/**
 * @brief Draw the toggle state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("debug %s   commands %d", debug.enabled ? "on" : "off",
                      debug.count),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  F1 debug  Esc quit", 10, 30, 16, GRAY);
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
  ddraw_render2d(&debug, view);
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
    fill_debug();
    draw();
  }
}

/**
 * @brief Open the window and set up the camera and debug drawing
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x28: Debug Draw");
  cam = (cam_t){{0, 2, 4}, 0.0f, 0.0f};
  ddraw_init(&debug);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
