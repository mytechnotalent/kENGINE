/**
 * @file game.c
 * @brief Walking through a 3D room built from a text map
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
#include "grid.h"
#include "walk.h"
#include "raylib.h"
#include "raymath.h"

// Movement speed in units per second.
#define SPEED 4.0f
// Turn speed in radians per second.
#define TURN_SPEED 1.8f
// Vertical field of view in degrees.
#define FOVY 60.0f
// Collision radius in map units.
#define RADIUS 0.3f
// Wall height in units.
#define WALL_H 2.0f
// Eye height in units.
#define EYE 1.6f
// Goal position on the floor.
#define GOAL_X 9.5f
#define GOAL_Y 6.5f

// The level: '#' is solid, '.' is floor.
static const char *const LEVEL[] = {
    "############", "#..........#", "#..##......#",
    "#..##..###.#", "#......#...#", "#..#...#...#",
    "#..#.......#", "#..........#", "############",
};
// Grid over the level.
static const grid_t grid = {12, 9, LEVEL};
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
 * @brief Turn and tilt with the arrow keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_look(float dt) {
  float turn = TURN_SPEED * dt;
  cam_turn(&cam, axis(KEY_RIGHT, KEY_LEFT) * turn,
           axis(KEY_UP, KEY_DOWN) * turn);
}

/**
 * @brief Move the camera with collision
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_move(float dt) {
  Vector2 p = {cam.pos.x, cam.pos.z};
  Vector2 step =
      walk_delta(&cam, axis(KEY_W, KEY_S), axis(KEY_D, KEY_A), SPEED * dt);
  p = grid_move(&grid, p, step, RADIUS);
  cam.pos.x = p.x, cam.pos.z = p.y;
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_look(dt);
  update_move(dt);
}

/**
 * @brief Draw one wall cube with visible edges
 *
 * @param x column
 * @param y row
 * @return none
 */
static void draw_wall(int x, int y) {
  Vector3 p = {(float)x + 0.5f, WALL_H / 2, (float)y + 0.5f};
  DrawCube(p, 1.0f, WALL_H, 1.0f, LIGHTGRAY);
  DrawCubeWires(p, 1.0f, WALL_H, 1.0f, GRAY);
}

/**
 * @brief Draw one cube per solid cell
 *
 * @param none
 * @return none
 */
static void draw_walls(void) {
  for (int y = 0; y < grid.height; ++y)
    for (int x = 0; x < grid.width; ++x)
      if (grid_solid(&grid, x, y))
        draw_wall(x, y);
}

/**
 * @brief Draw the goal cube
 *
 * @param none
 * @return none
 */
static void draw_goal(void) {
  Vector3 p = {GOAL_X, 0.5f, GOAL_Y};
  DrawCube(p, 1.0f, 1.0f, 1.0f, MAROON);
  DrawCubeWires(p, 1.0f, 1.0f, 1.0f, DARKGRAY);
}

/**
 * @brief Draw the floor, walls and goal
 *
 * @param none
 * @return none
 */
static void draw_level(void) {
  DrawPlane((Vector3){(float)grid.width / 2, 0, (float)grid.height / 2},
            (Vector2){(float)grid.width, (float)grid.height}, RAYWHITE);
  draw_walls();
  draw_goal();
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
  draw_level();
  EndMode3D();
}

/**
 * @brief Draw the camera state and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("pos %.1f %.1f  yaw %.0f", cam.pos.x, cam.pos.z,
                      cam.yaw * RAD2DEG),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  arrows look  Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(SKYBLUE);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x1E: First 3D Scene");
  cam = (cam_t){{1.5f, EYE, 1.5f}, PI / 2, 0.0f};
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
