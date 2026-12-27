/**
 * @file game.c
 * @brief Following a player around a larger world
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
#include "follow.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// The world is larger than the window.
static const Rectangle WORLD = {0, 0, 1600, 1200};
// Player speed in world units per second.
#define SPEED 400.0f
// Dead zone, look-ahead and smoothing.
static const Vector2 DEAD = {220, 140};
#define AHEAD 180.0f
#define SMOOTH 4.0f

// Player position and velocity.
static Vector2 player = {800, 600};
static Vector2 vel;
// Camera.
static follow_t cam;
// Landmarks in the world.
static const Vector2 MARKS[] = {
    {200, 200}, {1200, 300}, {700, 900}, {1400, 1000}};

/**
 * @brief World point to screen pixels
 *
 * @param p world point
 * @return screen point
 */
static Vector2 world_to_screen(Vector2 p) {
  return (Vector2){p.x - cam.pos.x + SCREEN_W / 2.0f,
                   p.y - cam.pos.y + SCREEN_H / 2.0f};
}

/**
 * @brief Move the player with WASD and clamp it to the world
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  vel = Vector2Scale(Vector2Normalize((Vector2){dx, dy}), SPEED);
  player = Vector2Add(player, Vector2Scale(vel, dt));
  player.x = Clamp(player.x, 0, WORLD.width);
  player.y = Clamp(player.y, 0, WORLD.height);
}

/**
 * @brief Advance the player and the camera
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_player(dt);
  follow_update(&cam, player, vel, dt);
  cam.pos =
      follow_clamp(cam.pos, (Vector2){SCREEN_W / 2.0f, SCREEN_H / 2.0f}, WORLD);
}

/**
 * @brief Draw a scrolling grid
 *
 * @param none
 * @return none
 */
static void draw_grid(void) {
  float x0 = fmodf(SCREEN_W / 2.0f - cam.pos.x, 100.0f);
  float y0 = fmodf(SCREEN_H / 2.0f - cam.pos.y, 100.0f);
  for (float x = x0; x < SCREEN_W; x += 100.0f)
    DrawLine((int)x, 0, (int)x, SCREEN_H, LIGHTGRAY);
  for (float y = y0; y < SCREEN_H; y += 100.0f)
    DrawLine(0, (int)y, SCREEN_W, (int)y, LIGHTGRAY);
}

/**
 * @brief Draw the world landmarks
 *
 * @param none
 * @return none
 */
static void draw_marks(void) {
  for (int i = 0; i < 4; ++i)
    DrawCircleV(world_to_screen(MARKS[i]), 10.0f, ORANGE);
}

/**
 * @brief Draw the dead zone
 *
 * @param none
 * @return none
 */
static void draw_dead(void) {
  DrawRectangleLines((int)(SCREEN_W / 2.0f - DEAD.x / 2),
                     (int)(SCREEN_H / 2.0f - DEAD.y / 2), (int)DEAD.x,
                     (int)DEAD.y, DARKGRAY);
}

/**
 * @brief Draw the world
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  draw_grid();
  draw_marks();
  draw_dead();
}

/**
 * @brief Draw the player
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  Vector2 p = world_to_screen(player);
  DrawRectangle((int)p.x - 8, (int)p.y - 8, 16, 16, MAROON);
}

/**
 * @brief Draw the positions
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("camera %.0f,%.0f  player %.0f,%.0f", cam.pos.x,
                      cam.pos.y, player.x, player.y),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move  Esc quit", 10, 30, 16, GRAY);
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
  draw_player();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x78: Camera Follow");
  follow_init(&cam, player, DEAD, AHEAD, SMOOTH);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
