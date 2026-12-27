/**
 * @file game.c
 * @brief A gun that lags behind the look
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
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include "panorama.h"
#include "sway.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Look speed in radians per second for the arrow keys.
#define TURN 2.5f
// Mouse sensitivity in radians per pixel.
#define SENS 0.004f
// Height of the gun's anchor above the bottom.
#define GUN_Y (SCREEN_H - 40)

// The sway and the heading.
static sway_t sway;
static float yaw;
// Mouse look waiting for the next step.
static Vector2 pending;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief One step's look from the arrow keys
 *
 * @param none
 * @return look delta in radians
 */
static Vector2 key_look(void) {
  float k = TURN * TICK_DT;
  return (Vector2){(float)(IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT)) * k,
                   (float)(IsKeyDown(KEY_DOWN) - IsKeyDown(KEY_UP)) * k};
}

/**
 * @brief Turn by a look delta and advance the sway one step
 *
 * @param mouse mouse share of the look, in radians
 * @return none
 */
static void tick(Vector2 mouse) {
  Vector2 look = Vector2Add(mouse, key_look());
  yaw += look.x;
  sway_update(&sway, look, TICK_DT);
}

/**
 * @brief Share the waiting mouse look between steps
 *
 * @param steps steps to run, may be zero
 * @return none
 */
static void run(int steps) {
  if (steps <= 0)
    return;
  Vector2 share = Vector2Scale(pending, 1.0f / (float)steps);
  for (int i = 0; i < steps; ++i)
    tick(share);
  pending = (Vector2){0};
}

/**
 * @brief Collect the mouse and run the fixed steps
 *
 * @param none
 * @return none
 */
static void update(void) {
  pending = Vector2Add(pending, Vector2Scale(GetMouseDelta(), SENS));
  run(ticker_update(&ticker, GetFrameTime(), MAX_TICKS));
}

/**
 * @brief Draw a horizon of posts that slides with the heading
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawLine(0, SCREEN_H / 2, SCREEN_W, SCREEN_H / 2, LIGHTGRAY);
  for (int i = 0; i <= SCREEN_W / PANO_POST; ++i)
    DrawRectangle((int)pano_x(i, yaw), SCREEN_H / 2 - 60, 6, 60, GRAY);
}

/**
 * @brief Draw the gun at its anchor plus the sway
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  Vector2 o = sway_offset(&sway);
  float x = SCREEN_W / 2.0f + o.x;
  float y = GUN_Y + o.y;
  DrawRectangle((int)x - 40, (int)y, 80, 30, MAROON);
  DrawRectangle((int)x - 6, (int)y - 26, 12, 26, MAROON);
}

/**
 * @brief Draw the heading, the sway readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Vector2 o = sway_offset(&sway);
  DrawText(TextFormat("yaw %.0f  sway %.1f, %.1f", yaw * RAD2DEG, o.x, o.y), 10,
           10, 16, DARKGRAY);
  DrawText("Mouse / arrows look  Esc quit", 10, 30, 16, GRAY);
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
  draw_gun();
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
 * @brief Open the window, hide the pointer and center the sway
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x85: Sway");
  sway_init(&sway);
  DisableCursor();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
