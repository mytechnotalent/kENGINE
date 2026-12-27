/**
 * @file game.c
 * @brief Players and seekers driven by 2D vectors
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
#include "input.h"
#include "motion2d.h"
#include "shape.h"
#include "raylib.h"
#include "raymath.h"

// Number of seekers.
#define SEEKERS 3
// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)
// Seeker radius in pixels.
#define SEEKER_R 10.0f
// Player speed in pixels per second.
#define SPEED 220.0f
// Seeker speed in pixels per second.
#define SEEK_SPEED 120.0f
// Distance a seeker stops at, in pixels.
#define STANDOFF 40.0f
// Half angle of the vision cone in radians (30 degrees).
#define HALF_ANGLE (PI / 6.0f)
// Cosine of the half angle.
#define COS_HALF 0.866f
// Length of the drawn cone edges in pixels.
#define CONE_LEN 140.0f

// Player center in screen pixels.
static Vector2 player;
// Seeker centers.
static Vector2 seekers[SEEKERS];
// Seeker start spots.
static const Vector2 starts[SEEKERS] = {{80, 80}, {720, 80}, {400, 380}};

/**
 * @brief Reset the player and the seekers
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player = (Vector2){(float)SCREEN_W / 2.0f, (float)SCREEN_H / 2.0f};
  for (int i = 0; i < SEEKERS; ++i)
    seekers[i] = starts[i];
}

/**
 * @brief Move the player, normalized so diagonals are not faster
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  motion_t m = motion_split(input_axis());
  player = Vector2Add(player, Vector2Scale(m.dir, SPEED * dt));
  player.x = Clamp(player.x, HALF, SCREEN_W - HALF);
  player.y = Clamp(player.y, HALF, SCREEN_H - HALF);
}

/**
 * @brief Move every seeker toward the player
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_seekers(float dt) {
  for (int i = 0; i < SEEKERS; ++i) {
    float d = Vector2Distance(seekers[i], player);
    if (d > STANDOFF)
      seekers[i] = motion_seek(seekers[i], player, SEEK_SPEED * dt);
  }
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
  update_seekers(dt);
  if (input_reset())
    reset();
}

/**
 * @brief Draw one cone edge
 *
 * @param dir unit direction
 * @return none
 */
static void draw_ray(Vector2 dir) {
  Vector2 end = Vector2Add(player, Vector2Scale(dir, CONE_LEN));
  DrawLineV(player, end, LIGHTGRAY);
}

/**
 * @brief Draw the vision cone
 *
 * @param facing direction the player looks in
 * @return none
 */
static void draw_cone(Vector2 facing) {
  motion_t f = motion_split(facing);
  draw_ray(Vector2Rotate(f.dir, -HALF_ANGLE));
  draw_ray(Vector2Rotate(f.dir, HALF_ANGLE));
}

/**
 * @brief Draw every seeker, red inside the cone
 *
 * @param facing direction the player looks in
 * @return none
 */
static void draw_seekers(Vector2 facing) {
  for (int i = 0; i < SEEKERS; ++i) {
    Vector2 offset = Vector2Subtract(seekers[i], player);
    Color c = motion_in_cone(facing, offset, COS_HALF) ? RED : GRAY;
    shape_seeker(seekers[i], SEEKER_R, c);
  }
}

/**
 * @brief Draw everything in the world
 *
 * @param facing direction the player looks in
 * @return none
 */
static void draw_world(Vector2 facing) {
  draw_cone(facing);
  draw_seekers(facing);
  shape_player(player, PLAYER_SIZE, MAROON);
}

/**
 * @brief Draw the distance to the first seeker and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  float d = Vector2Distance(seekers[0], player);
  DrawText(TextFormat("distance: %.0f", d), 10, 10, 16, DARKGRAY);
  DrawText("WASD move, mouse aims, R resets", 10, 30, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  Vector2 facing = Vector2Subtract(GetMousePosition(), player);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_world(facing);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0C: Vectors");
  SetTargetFPS(60);
  reset();
  loop();
  CloseWindow();
  return 0;
}
