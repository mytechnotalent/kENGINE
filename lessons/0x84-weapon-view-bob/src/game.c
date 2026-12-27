/**
 * @file game.c
 * @brief A gun that sways as you walk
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
#include "bob.h"
#include "ticker.h"
#include "raylib.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Walk speed in pixels per second.
#define WALK 140.0f
// Ground dot spacing.
#define DOT 40
// Height of the gun's anchor above the bottom.
#define GUN_Y (SCREEN_H - 40)

// The bob and the distance walked.
static bob_t bob;
static float dist;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Whether a walk key is held
 *
 * @param none
 * @return true when moving
 */
static bool moving(void) {
  return IsKeyDown(KEY_A) || IsKeyDown(KEY_D) || IsKeyDown(KEY_W) ||
         IsKeyDown(KEY_S) || IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_RIGHT) ||
         IsKeyDown(KEY_UP) || IsKeyDown(KEY_DOWN);
}

/**
 * @brief Walk one step at full speed if any key is held
 *
 * @param none
 * @return none
 */
static void tick(void) {
  float speed = moving() ? WALK : 0.0f;
  bob_update(&bob, speed, TICK_DT);
  dist += speed * TICK_DT;
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Draw scrolling ground dots to sell the walk
 *
 * @param none
 * @return none
 */
static void draw_ground(void) {
  int start = (int)dist % DOT;
  for (int x = -start; x < SCREEN_W; x += DOT)
    DrawRectangle(x, SCREEN_H - 16, 8, 16, LIGHTGRAY);
}

/**
 * @brief Draw the gun at its anchor plus the sway
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  Vector2 o = bob_offset(&bob);
  float x = SCREEN_W / 2.0f + o.x;
  float y = GUN_Y + o.y;
  DrawRectangle((int)x - 40, (int)y, 80, 30, MAROON);
  DrawRectangle((int)x - 6, (int)y - 26, 12, 26, MAROON);
}

/**
 * @brief Draw the sway readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Vector2 o = bob_offset(&bob);
  DrawText(TextFormat("amount %.2f  offset %.1f, %.1f", bob.amount, o.x, o.y),
           10, 10, 16, DARKGRAY);
  DrawText("WASD / arrows walk  Esc quit", 10, 30, 16, GRAY);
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
  draw_ground();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x84: View Bob");
  bob_init(&bob);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
