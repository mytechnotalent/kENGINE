/**
 * @file game.c
 * @brief A fly camera over a 3D grid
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
#include "raylib.h"
#include "raymath.h"

// Movement speed in units per second.
#define SPEED 8.0f
// Turn speed in radians per second.
#define TURN_SPEED 1.8f
// Vertical field of view in degrees.
#define FOVY 60.0f

// The camera.
static cam_t cam;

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
 * @brief Read the keys and move the camera
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  float turn = TURN_SPEED * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
  cam.pos.y += axis(KEY_E, KEY_Q) * SPEED * dt;
}

/**
 * @brief Draw the grid and the test objects
 *
 * @param none
 * @return none
 */
static void draw_objects(void) {
  DrawGrid(40, 1.0f);
  DrawCube((Vector3){0, 1, -5}, 2, 2, 2, MAROON);
  DrawCubeWires((Vector3){0, 1, -5}, 2, 2, 2, DARKGRAY);
  DrawCube((Vector3){4, 0.5f, -8}, 1, 1, 1, BLUE);
}

/**
 * @brief Draw the 3D world through the camera
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Camera3D view = cam_view(&cam, FOVY);
  BeginMode3D(view);
  draw_objects();
  EndMode3D();
}

/**
 * @brief Draw the camera state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("pos %.1f %.1f %.1f  yaw %.0f  pitch %.0f", cam.pos.x,
                      cam.pos.y, cam.pos.z, cam.yaw * RAD2DEG,
                      cam.pitch * RAD2DEG),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  Q/E down/up  arrows look  Esc quit", 10, 30, 16, GRAY);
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1D: 3D Camera");
  cam = (cam_t){{0, 2, 5}, 0.0f, 0.0f};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
