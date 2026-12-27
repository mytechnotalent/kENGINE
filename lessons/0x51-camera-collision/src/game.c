/**
 * @file game.c
 * @brief A third-person boom that pulls in near walls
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
#include "arm.h"
#include "camera3d.h"
#include "collide3d.h"
#include "raylib.h"
#include "raymath.h"

// Player speed and camera turn speed.
#define SPEED 6.0f
#define TURN 1.8f
// Field of view in degrees.
#define FOVY 60.0f

// Walls, pillar and floor of the room.
static const box_t WALLS[] = {
    {{-10, 0, -10}, {-9.5f, 4, 10}}, {{9.5f, 0, -10}, {10, 4, 10}},
    {{-10, 0, -10}, {10, 4, -9.5f}}, {{-10, 0, 9.5f}, {10, 4, 10}},
    {{-2, 0, -2}, {2, 4, 2}},        {{-10, -1, -10}, {10, -0.02f, 10}},
};
// Number of boxes.
#define WALL_COUNT (int)(sizeof(WALLS) / sizeof(WALLS[0]))

// Player center.
static Vector3 player;
// Camera orientation.
static cam_t cam;
// Boom.
static arm_t arm;
// Current eye position.
static Vector3 eye;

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
 * @brief Move the player on the floor
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dz = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  player.x = Clamp(player.x + dx * SPEED * dt, -8.5f, 8.5f);
  player.z = Clamp(player.z + dz * SPEED * dt, -8.5f, 8.5f);
}

/**
 * @brief Turn the camera and change the boom length
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_keys(float dt) {
  float turn = TURN * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
  arm.desired = Clamp(arm.desired + GetMouseWheelMove(), arm.min, 10.0f);
}

/**
 * @brief Nearest wall along a ray
 *
 * @param origin ray origin
 * @param dir unit direction
 * @return distance, or -1 when nothing was hit
 */
static float nearest_hit(Vector3 origin, Vector3 dir) {
  float best = -1.0f, t;
  for (int i = 0; i < WALL_COUNT; ++i)
    if (ray_box(origin, dir, WALLS[i], &t) && (best < 0.0f || t < best))
      best = t;
  return best;
}

/**
 * @brief Cast the boom and place the eye
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_camera(float dt) {
  Vector3 pivot = Vector3Add(player, (Vector3){0, 1.2f, 0});
  Vector3 dir = Vector3Negate(cam_forward(&cam));
  float hit = nearest_hit(pivot, dir);
  arm_update(&arm, hit, dt);
  eye = arm_eye(pivot, dir, &arm);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt);
  update_keys(dt);
  update_camera(dt);
}

/**
 * @brief Draw the walls and pillars
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int i = 0; i < WALL_COUNT; ++i) {
    Vector3 c = Vector3Scale(Vector3Add(WALLS[i].min, WALLS[i].max), 0.5f);
    Vector3 s = Vector3Subtract(WALLS[i].max, WALLS[i].min);
    DrawCubeV(c, s, LIGHTGRAY);
    DrawCubeWiresV(c, s, DARKGRAY);
  }
}

/**
 * @brief Draw the world contents
 *
 * @param pivot camera target
 * @return none
 */
static void draw_contents(Vector3 pivot) {
  DrawGrid(20, 1.0f);
  draw_walls();
  if (arm.length >= arm.min)
    DrawCubeV(player, (Vector3){1, 2, 1}, MAROON);
  DrawLine3D(pivot, eye, GOLD);
}

/**
 * @brief Draw the 3D world and the boom line
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  Vector3 pivot = Vector3Add(player, (Vector3){0, 1.2f, 0});
  Camera3D view = {eye, pivot, {0, 1, 0}, FOVY, CAMERA_PERSPECTIVE};
  BeginMode3D(view);
  draw_contents(pivot);
  EndMode3D();
}

/**
 * @brief Draw the boom state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("arm %.2f of %.2f   %s", arm.length, arm.desired,
                      arm.length < arm.desired - 0.05f ? "pulled in" : "free"),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  wheel: boom  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Set up the player, camera, boom and frame cap
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  arm_init(&arm, 6.0f, 1.0f, 0.4f);
  cam = (cam_t){{0, 2, 10}, 0.0f, 0.0f};
  player = (Vector3){0, 1, 6};
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x51: Camera Collision");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
