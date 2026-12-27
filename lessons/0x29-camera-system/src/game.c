/**
 * @file game.c
 * @brief Orbit and follow cameras over a moving target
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
#include "camctrl.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Target radius of the circular path.
#define PATH_RADIUS 5.0f
// Target height in world units.
#define TARGET_Y 1.0f
// Orbit speed of the target.
#define PATH_SPEED 0.6f
// Camera turn speed in radians per second.
#define TURN_SPEED 1.5f
// Zoom step per key press.
#define ZOOM_STEP 1.0f
// Smoothing rate.
#define SMOOTH 6.0f
// Field of view in degrees.
#define FOVY 60.0f

// Mode names for the HUD.
static const char *MODE_NAMES[] = {"orbit", "follow"};
// Camera state.
static camctrl_t ctrl;
// Smoothed eye position.
static Vector3 eye;
// Target animation phase.
static float phase;

/**
 * @brief Move the target around a circle
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_target(float dt) {
  phase += dt * PATH_SPEED;
  ctrl.target =
      (Vector3){cosf(phase) * PATH_RADIUS, TARGET_Y, sinf(phase) * PATH_RADIUS};
}

/**
 * @brief Read the yaw and pitch keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_look(float dt) {
  float turn = TURN_SPEED * dt;
  ctrl.yaw -= (float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * turn;
  ctrl.pitch += (float)(IsKeyDown(KEY_UP) - IsKeyDown(KEY_DOWN)) * turn;
  ctrl.pitch = Clamp(ctrl.pitch, -1.3f, 1.3f);
}

/**
 * @brief Read the zoom wheel and keys
 *
 * @param none
 * @return none
 */
static void update_zoom(void) {
  float wheel = GetMouseWheelMove();
  float keys = (float)(IsKeyPressed(KEY_EQUAL) - IsKeyPressed(KEY_MINUS));
  ctrl.dist += (wheel + keys) * ZOOM_STEP;
  ctrl.dist = Clamp(ctrl.dist, CAMCTRL_MIN, CAMCTRL_MAX);
}

/**
 * @brief Read the camera keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_controls(float dt) {
  update_look(dt);
  update_zoom();
  if (IsKeyPressed(KEY_C))
    camctrl_next(&ctrl);
}

/**
 * @brief Advance the target, the controls and the smoothing
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_target(dt);
  update_controls(dt);
  eye = camctrl_smooth(eye, camctrl_position(&ctrl), SMOOTH, dt);
}

/**
 * @brief Draw the world through the camera
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = {eye, ctrl.target, {0, 1, 0}, FOVY, CAMERA_PERSPECTIVE};
  BeginMode3D(view);
  DrawGrid(40, 1.0f);
  DrawCubeV(ctrl.target, (Vector3){1, 1, 1}, MAROON);
  DrawLine3D(eye, ctrl.target, LIGHTGRAY);
  EndMode3D();
}

/**
 * @brief Draw the mode and key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("mode: %s   dist: %.1f", MODE_NAMES[ctrl.mode], ctrl.dist), 10,
      10, 16, DARKGRAY);
  DrawText("arrows: angle  wheel: zoom  C: mode  Esc: quit", 10, 30, 16, GRAY);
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
 * @brief Open the window and start the camera
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x29: Camera");
  camctrl_init(&ctrl);
  eye = camctrl_position(&ctrl);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
