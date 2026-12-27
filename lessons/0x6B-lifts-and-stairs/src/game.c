/**
 * @file game.c
 * @brief Riding a lift and walking up stairs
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
#include "lift.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Pixels per world unit.
#define SCALE 60.0f
// Ground line.
#define GROUND 400.0f
// Player half width and speed.
#define HALF 10.0f
#define SPEED 220.0f
// Lift area on screen.
#define LIFT_X0 600.0f
#define LIFT_X1 700.0f
// Highest rise the player can step up.
#define STEP 1.1f
// Height of the ledge the lift leads to.
#define LEDGE 4.0f
// Player height.
#define PLAYER_H 1.8f

// The lift.
static lift_t lift;
// Player x and feet height.
static float px = 100.0f;
static float feet;

/**
 * @brief Screen y of a world height
 *
 * @param h height
 * @return pixel row
 */
static float screen_y(float h) { return GROUND - h * SCALE; }

/**
 * @brief Floor height of the ground, the stairs and the landing
 *
 * @param x position, left of the lift
 * @return height
 */
static float stair_height(float x) {
  if (x < 300.0f)
    return 0.0f;
  float s = (x - 300.0f) / 60.0f;
  return s >= 3.0f ? 3.0f : floorf(s) + 1.0f;
}

/**
 * @brief Whether a position is over the platform
 *
 * @param x position
 * @return true inside the lift area
 */
static bool over_lift(float x) { return x > LIFT_X0 && x < LIFT_X1; }

/**
 * @brief Floor height at any position
 *
 * @param x position
 * @return height
 */
static float floor_at(float x) {
  if (over_lift(x))
    return lift_height(&lift);
  return x >= LIFT_X1 ? LEDGE : stair_height(x);
}

/**
 * @brief Go to a position when its floor is not too high to step on
 *
 * @param x new position
 * @param riding true when the platform already moved the feet
 * @return none
 */
static void step_to(float x, bool riding) {
  if (floor_at(x) - feet > STEP)
    return;
  px = x;
  if (!riding || !over_lift(x))
    feet = floor_at(x);
}

/**
 * @brief Move the player horizontally
 *
 * @param dt seconds since the last frame
 * @param riding true when standing on the platform
 * @return none
 */
static void update_player(float dt, bool riding) {
  float d = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  step_to(Clamp(px + d * SPEED * dt, HALF, (float)SCREEN_W - HALF), riding);
}

/**
 * @brief Trigger and advance the lift
 *
 * @param dt seconds since the last frame
 * @return height change of the platform
 */
static float update_lift(float dt) {
  float delta;
  if (IsKeyPressed(KEY_SPACE))
    lift_trigger(&lift);
  lift_update(&lift, dt, &delta);
  return delta;
}

/**
 * @brief Advance one frame: the lift carries the rider, then the player walks
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  bool riding = over_lift(px) && lift_supports(&lift, feet);
  float delta = update_lift(dt);
  if (riding)
    feet += delta;
  update_player(dt, riding);
}

/**
 * @brief Draw the staircase
 *
 * @param none
 * @return none
 */
static void draw_stairs(void) {
  for (int i = 0; i < 3; ++i)
    DrawRectangle(300 + i * 60, (int)screen_y((float)(i + 1)), 60,
                  (int)((float)(i + 1) * SCALE), LIGHTGRAY);
  DrawRectangle(480, (int)screen_y(3.0f), 120, (int)(3.0f * SCALE), LIGHTGRAY);
  DrawRectangle((int)LIFT_X1, (int)screen_y(LEDGE), 100, (int)(LEDGE * SCALE),
                LIGHTGRAY);
}

/**
 * @brief Draw the lift and the player
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_stairs();
  DrawRectangle((int)LIFT_X0, (int)screen_y(lift_height(&lift)), 100, 8,
                DARKBLUE);
  DrawRectangle((int)(px - HALF), (int)screen_y(feet + PLAYER_H),
                (int)(2 * HALF), (int)(PLAYER_H * SCALE), ORANGE);
}

/**
 * @brief Draw the heights and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("feet %.2f  lift %.2f", feet, lift_height(&lift)), 10, 10,
           16, DARKGRAY);
  DrawText("A/D move  Space lift  Esc quit", 10, 30, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6B: Lifts");
  lift_init(&lift, 0.0f, 4.0f);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
