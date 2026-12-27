/**
 * @file game.c
 * @brief Climbing a staircase whose rise you tune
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
#include "stairs.h"
#include "raylib.h"
#include "raymath.h"

// Pixels per world unit.
#define SCALE 50.0f
// Ground line.
#define GROUND 400.0f
// First step x and step width.
#define X0 200.0f
#define W 80.0f
// Player half width and speed.
#define HALF 12.0f
#define SPEED 240.0f
// Maximum climbable rise.
#define MAX_RISE 1.2f
// Number of steps.
#define STEPS 6

// The staircase.
static stairs_t stairs;
// Current rise in tenths of a unit, whole steps never pick up rounding.
static int tenths = 10;
// Player x.
static float px = 100.0f;

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Height of the floor at a position
 *
 * @param x position
 * @return height
 */
static float stair_height(float x) {
  int i = (int)((x - X0) / W);
  if (i < 0)
    return 0.0f;
  i = i >= stairs.count ? stairs.count - 1 : i;
  return stairs.heights[i];
}

/**
 * @brief Move the player, refusing unclimbable upward steps
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float nx = Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF);
  if (stairs_can_step(stair_height(px), stair_height(nx), MAX_RISE))
    px = nx;
}

/**
 * @brief Build the staircase with the current rise
 *
 * @param none
 * @return none
 */
static void rebuild(void) {
  stairs_build(&stairs, STEPS, 0.0f, (float)tenths * 0.1f);
}

/**
 * @brief Change the rise by one tenth per key press
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  int d = IsKeyPressed(KEY_UP) - IsKeyPressed(KEY_DOWN);
  if (d == 0)
    return;
  tenths = tenths + d < 2 ? 2 : (tenths + d > 20 ? 20 : tenths + d);
  rebuild();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_keys();
  update_player(dt);
}

/**
 * @brief Draw the staircase blocks
 *
 * @param none
 * @return none
 */
static void draw_stairs(void) {
  for (int i = 0; i < stairs.count; ++i)
    DrawRectangle((int)(X0 + (float)i * W), (int)screen_y(stairs.heights[i]),
                  i == stairs.count - 1 ? SCREEN_W : (int)W,
                  (int)(stairs.heights[i] * SCALE), LIGHTGRAY);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  float h = stair_height(px);
  DrawRectangle((int)(px - HALF), (int)screen_y(h + 1.8f), (int)(2 * HALF),
                (int)(1.8f * SCALE), ORANGE);
}

/**
 * @brief Draw the rise and climbability
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("rise %.1f  %s", (float)tenths * 0.1f,
                      stairs_climbable(&stairs, MAX_RISE) ? "climbable"
                                                          : "too steep"),
           10, 10, 20,
           stairs_climbable(&stairs, MAX_RISE) ? DARKGREEN : MAROON);
  DrawText("A/D move  up/down rise  Esc quit", 10, 40, 16, GRAY);
}

/**
 * @brief Draw the ground, the stairs and the player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  DrawLine(0, (int)GROUND, SCREEN_W, (int)GROUND, DARKGRAY);
  draw_stairs();
  draw_player();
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6C: Stairs");
  rebuild();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
