/**
 * @file game.c
 * @brief A bouncy square to package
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
#include "raylib.h"
#include "raymath.h"

// Square size in pixels.
#define SIZE 40.0f
// Half the square.
#define HALF (SIZE / 2.0f)
// Speed in pixels per second.
#define SPEED 240.0f

// Square center and velocity.
static Vector2 pos;
static Vector2 vel = {SPEED, SPEED * 0.7f};

/**
 * @brief Center the square
 *
 * @param none
 * @return none
 */
static void reset(void) { pos = (Vector2){SCREEN_W / 2.0f, SCREEN_H / 2.0f}; }

/**
 * @brief Reverse a velocity and pull a coordinate inside
 *
 * @param p coordinate
 * @param v velocity on that axis
 * @param max largest allowed value
 * @return none
 */
static void bounce(float *p, float *v, float max) {
  if (*p < HALF || *p > max - HALF)
    *v = -*v, *p = Clamp(*p, HALF, max - HALF);
}

/**
 * @brief Move and bounce the square
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  pos.x += vel.x * dt, pos.y += vel.y * dt;
  bounce(&pos.x, &vel.x, (float)SCREEN_W);
  bounce(&pos.y, &vel.y, (float)SCREEN_H);
}

/**
 * @brief Draw the square and the hint
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
  DrawRectangle((int)(pos.x - HALF), (int)(pos.y - HALF), (int)SIZE, (int)SIZE,
                MAROON);
  DrawText("Packaged app - Esc to quit", 10, 10, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x3E: Packaging");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
