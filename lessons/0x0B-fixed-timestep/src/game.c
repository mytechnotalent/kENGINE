/**
 * @file game.c
 * @brief Fixed-step simulation with interpolated rendering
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
#include "shape.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Longest frame the simulation believes, in seconds.
#define MAX_FRAME 0.25f
// Maximum catch-up ticks per frame.
#define MAX_TICKS 5
// Square size in pixels.
#define SQUARE 32.0f
// Half the square.
#define HALF (SQUARE / 2.0f)
// Speed in pixels per tick.
#define SPEED 4.0f

// Fixed-step clock.
static ticker_t ticker;
// Position before and after the latest tick, for interpolation.
static float prev_x, cur_x;
// Horizontal direction.
static float dir = 1.0f;

/**
 * @brief Put the square back at the left edge
 *
 * @param none
 * @return none
 */
static void sim_reset(void) {
  ticker_init(&ticker, TICK_DT);
  prev_x = HALF;
  cur_x = HALF;
  dir = 1.0f;
}

/**
 * @brief Advance the simulation by exactly one fixed step
 *
 * @param none
 * @return none
 */
static void sim_tick(void) {
  prev_x = cur_x;
  cur_x += dir * SPEED;
  if (cur_x > SCREEN_W - HALF || cur_x < HALF) {
    dir = -dir;
    cur_x = Clamp(cur_x, HALF, SCREEN_W - HALF);
  }
}

/**
 * @brief Run this frame's ticks and handle the keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = fminf(GetFrameTime(), MAX_FRAME);
  int steps = ticker_update(&ticker, dt, MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    sim_tick();
  if (input_reset())
    sim_reset();
}

/**
 * @brief Apply the selected FPS cap
 *
 * @param none
 * @return none
 */
static void cap_fps(void) {
  int fps = input_fps();
  if (fps >= 0)
    SetTargetFPS(fps);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  float a = ticker_alpha(&ticker);
  BeginDrawing();
  ClearBackground(RAYWHITE);
  shape_square(Lerp(prev_x, cur_x, a), SCREEN_H / 2.0f, SQUARE, MAROON);
  shape_hud(ticker.ticks, a, SCREEN_H - 60);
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
    cap_fps();
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0B: Fixed Timestep");
  SetTargetFPS(60);
  sim_reset();
  loop();
  CloseWindow();
  return 0;
}
