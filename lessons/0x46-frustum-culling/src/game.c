/**
 * @file game.c
 * @brief Culling spheres against the camera frustum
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "camera3d.h"
#include "frustum.h"
#include "raylib.h"
#include "raymath.h"

// Number of objects.
#define COUNT 120
// Field of view in degrees.
#define FOVY 60.0f
// Narrower field of view used by the test, so culled spheres stay on screen.
#define CULL_FOVY 40.0f
// Camera speed and turn speed.
#define SPEED 8.0f
#define TURN 1.8f

/**
 * @brief One cullable sphere
 */
typedef struct {
  Vector3 pos; // Center.
  float r;     // Radius.
} object_t;

// Colors by object.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

// Every object.
static object_t objs[COUNT];
// The camera.
static cam_t cam;
// Culling on.
static bool cull = true;
// Spheres that passed the test this frame.
static int kept;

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
 * @param none
 * @return none
 */
static void update_camera(void) {
  float dt = GetFrameTime();
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Scatter objects through a box in front of the start
 *
 * @param none
 * @return none
 */
static void spawn_objects(void) {
  for (int i = 0; i < COUNT; ++i)
    objs[i] =
        (object_t){{(float)GetRandomValue(-12, 12), (float)GetRandomValue(0, 6),
                    (float)GetRandomValue(-30, 4)},
                   0.6f};
}

/**
 * @brief Build the frustum of the current camera
 *
 * @param fr frustum
 * @return none
 */
static void make_frustum(frustum_t *fr) {
  frustum_from_camera(fr, cam.pos, cam_forward(&cam), CULL_FOVY,
                      (float)SCREEN_W / (float)SCREEN_H, 0.1f, 40.0f);
}

/**
 * @brief Draw one sphere, gray when the test rejected it
 *
 * @param i object index
 * @param seen test result
 * @return none
 */
static void draw_object(int i, bool seen) {
  kept += seen;
  DrawSphere(objs[i].pos, objs[i].r, seen ? COLORS[i % 4] : LIGHTGRAY);
}

/**
 * @brief Draw every object, testing when culling is on
 *
 * @param none
 * @return none
 */
static void draw_objects(void) {
  frustum_t fr;
  make_frustum(&fr);
  kept = 0;
  for (int i = 0; i < COUNT; ++i)
    draw_object(i, !cull || frustum_sphere(&fr, objs[i].pos, objs[i].r));
}

/**
 * @brief Draw the grid and the objects
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(20, 1.0f);
  draw_objects();
  EndMode3D();
}

/**
 * @brief Draw the culling state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("culling %s   kept %d of %d", cull ? "on" : "off", kept,
                      COUNT),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  C: culling  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Update the camera and read the culling key
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_camera();
  if (IsKeyPressed(KEY_C))
    cull = !cull;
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
 * @brief Open the window and spawn the objects
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x46: Frustum Culling");
  cam = (cam_t){{0, 2, 8}, 0.0f, 0.0f};
  spawn_objects();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
