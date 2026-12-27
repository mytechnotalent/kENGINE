/**
 * @file game.c
 * @brief Picking spheres with the mouse and placing them on the floor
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
#include "raycast.h"
#include "raylib.h"
#include "raymath.h"

// Number of spheres.
#define COUNT 6
// Field of view in degrees.
#define FOVY 60.0f
// Camera speed and turn speed.
#define SPEED 8.0f
#define TURN 1.8f

// Sphere colors.
static const Color COLORS[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};

// Sphere centers and radii.
static Vector3 centers[COUNT];
static const float radii[COUNT] = {0.8f, 0.6f, 1.0f, 0.7f, 0.9f, 0.5f};
// The camera.
static cam_t cam;
// The picking ray.
static ray_t ray;
// Picked sphere, -1 for none.
static int picked = -1;
// Ground hit.
static bool ground_hit;
static Vector3 ground_point;
// Ray of the last click, kept in the world so it can be seen from the side.
static bool shot;
static Vector3 shot_from, shot_to;

/**
 * @brief Scatter the spheres
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < COUNT; ++i)
    centers[i] = (Vector3){(float)GetRandomValue(-6, 6), radii[i],
                           (float)GetRandomValue(-10, 2)};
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
 * @brief Turn and move the camera
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  cam_move(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), dt, SPEED);
}

/**
 * @brief Rebuild the mouse ray and run the pick and ground tests
 *
 * @param none
 * @return none
 */
static void update_ray(void) {
  Vector2 size = {(float)SCREEN_W, (float)SCREEN_H};
  float t;
  ray = ray_from_screen(GetMousePosition(), size, cam.pos, cam_forward(&cam),
                        FOVY);
  picked = pick_nearest(ray, centers, radii, COUNT, &t);
  ground_hit = ray_ground(ray, 0.0f, &ground_point);
}

/**
 * @brief Keep the ray of a click so the camera can walk around it
 *
 * @param none
 * @return none
 */
static void record_shot(void) {
  if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    return;
  shot = true;
  shot_from = ray.origin;
  shot_to = ground_hit ? ground_point : ray_at(ray, 20.0f);
}

/**
 * @brief Move the picked sphere to the ground point on click
 *
 * @param none
 * @return none
 */
static void place(void) {
  if (picked < 0 || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    return;
  if (ground_hit)
    centers[picked] = Vector3Add(ground_point, (Vector3){0, radii[picked], 0});
}

/**
 * @brief Draw one sphere, highlighted when picked
 *
 * @param i index
 * @return none
 */
static void draw_sphere_one(int i) {
  Color c = i == picked ? RED : COLORS[i % 4];
  DrawSphere(centers[i], radii[i], c);
  DrawSphereWires(centers[i], radii[i], 8, 8, DARKGRAY);
}

/**
 * @brief Draw every sphere
 *
 * @param none
 * @return none
 */
static void draw_spheres(void) {
  for (int i = 0; i < COUNT; ++i)
    draw_sphere_one(i);
}

/**
 * @brief Draw the last clicked ray and the current ground hit
 *
 * @param none
 * @return none
 */
static void draw_ray(void) {
  if (shot)
    DrawLine3D(shot_from, shot_to, ORANGE);
  if (ground_hit)
    DrawSphere(ground_point, 0.12f, GOLD);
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
  draw_spheres();
  draw_ray();
  EndMode3D();
}

/**
 * @brief Draw the picked index and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("picked %d   ground %s", picked, ground_hit ? "hit" : "miss"),
      10, 10, 16, DARKGRAY);
  DrawText("WASD camera  arrows look  click: cast and move picked  Esc quit",
           10, 30, 16, GRAY);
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
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_camera(dt);
  update_ray();
  record_shot();
  place();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x49: Picking");
  cam = (cam_t){{0, 5, 12}, 0.0f, -0.35f};
  spawn();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
