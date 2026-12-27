/**
 * @file game.c
 * @brief Sphere-box tests and a camera ray in a room of boxes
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
#include "collide3d.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Number of boxes.
#define COUNT 12
// Collider radius.
#define RADIUS 0.8f
// Movement speed and camera turn speed.
#define SPEED 6.0f
// Length of one dash in world units.
#define DASH 6.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// Every box.
static box_t boxes[COUNT];
// The moving sphere.
static sphere_t sphere = {{0, 1, 0}, RADIUS};
// The camera.
static cam_t cam;
// Ray hit state.
static bool ray_hit;
static Vector3 hit_point;

/**
 * @brief Scatter boxes around the origin
 *
 * @param none
 * @return none
 */
static void spawn_boxes(void) {
  for (int i = 0; i < COUNT; ++i) {
    Vector3 c = {(float)GetRandomValue(-8, 8), 1.0f,
                 (float)GetRandomValue(-10, 4)};
    boxes[i] = box_make(c, (Vector3){0.8f, 1.0f, 0.8f});
  }
}

/**
 * @brief Jump away from the camera, stopping at the first box in the way
 *
 * @param none
 * @return none
 */
static void dash(void) {
  Vector3 move = {0, 0, -DASH}, half = {RADIUS, RADIUS, RADIUS};
  box_t start = box_make(sphere.center, half);
  float best = 1.0f, t;
  for (int i = 0; i < COUNT; ++i)
    best = box_sweep(start, move, boxes[i], &t) ? fminf(best, t) : best;
  sphere.center = Vector3Add(sphere.center, Vector3Scale(move, best));
}

/**
 * @brief Move the sphere on the floor with WASD
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void move_sphere(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dz = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  sphere.center.x = Clamp(sphere.center.x + dx * SPEED * dt, -14.0f, 14.0f);
  sphere.center.z = Clamp(sphere.center.z + dz * SPEED * dt, -14.0f, 14.0f);
}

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
 * @brief Turn the camera with the arrows
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  if (IsKeyPressed(KEY_F))
    dash();
  move_sphere(dt);
}

/**
 * @brief Draw one box, red when the sphere touches it
 *
 * @param i box index
 * @return none
 */
static void draw_box(int i) {
  box_t b = boxes[i];
  Vector3 c = Vector3Scale(Vector3Add(b.min, b.max), 0.5f);
  Vector3 size = Vector3Subtract(b.max, b.min);
  DrawCubeV(c, size, sphere_box(sphere, b) ? RED : GRAY);
  DrawCubeWiresV(c, size, DARKGRAY);
}

/**
 * @brief Draw every box
 *
 * @param none
 * @return none
 */
static void draw_boxes(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_box(i);
}

/**
 * @brief Nearest box hit along a ray
 *
 * @param origin ray origin
 * @param dir ray direction
 * @return distance, or a huge value on a miss
 */
static float nearest_box(Vector3 origin, Vector3 dir) {
  float best = 1e9f, t;
  for (int i = 0; i < COUNT; ++i)
    if (ray_box(origin, dir, boxes[i], &t))
      best = fminf(best, t);
  return best;
}

/**
 * @brief Cast the camera ray and remember the hit
 *
 * @param none
 * @return none
 */
static void cast_ray(void) {
  Vector3 fwd = cam_forward(&cam);
  float best = nearest_box(cam.pos, fwd);
  ray_hit = best < 1e9f;
  if (ray_hit)
    hit_point = Vector3Add(cam.pos, Vector3Scale(fwd, best));
}

/**
 * @brief Draw the ray hit marker
 *
 * @param none
 * @return none
 */
static void draw_marker(void) {
  if (ray_hit)
    DrawSphere(hit_point, 0.15f, GOLD);
}

/**
 * @brief Number of boxes overlapping the sphere
 *
 * @param none
 * @return count
 */
static int overlaps(void) {
  int n = 0;
  for (int i = 0; i < COUNT; ++i)
    n += sphere_box(sphere, boxes[i]);
  return n;
}

/**
 * @brief Draw the counts and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("overlaps %d   ray %s", overlaps(), ray_hit ? "hit" : "miss"),
      10, 10, 16, DARKGRAY);
  DrawText("WASD sphere  F: dash away  arrows look  Esc quit", 10, 30, 16,
           GRAY);
}

/**
 * @brief Draw the 3D world
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  BeginMode3D(cam_view(&cam, FOVY));
  DrawGrid(30, 1.0f);
  draw_boxes();
  DrawSphere(sphere.center, sphere.radius, MAROON);
  draw_marker();
  EndMode3D();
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
    cast_ray();
    draw();
  }
}

/**
 * @brief Open the window and spawn the boxes
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x48: 3D Collision");
  cam = (cam_t){{0, 4, 10}, 0.0f, -0.3f};
  spawn_boxes();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
