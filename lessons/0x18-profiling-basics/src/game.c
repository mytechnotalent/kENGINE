/**
 * @file game.c
 * @brief Timing the update, the draw and the frame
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
#include "prof.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Frame budget in milliseconds (60 FPS).
#define BUDGET (1000.0f / 60.0f)
// A frame counts as late above this many milliseconds.
#define LATE_MS (BUDGET + 1.0f)
// Iterations of the heavy loop.
#define HEAVY_LOOPS 30000000
// Bar length in pixels per millisecond.
#define BAR_SCALE 10.0f

// Update time.
static prof_t update_prof;
// Draw time.
static prof_t draw_prof;
// Whole frame time.
static prof_t frame_prof;
// Whether the heavy work runs.
static bool heavy;
// Keeps the heavy loop from being optimized away.
static volatile float sink;

/**
 * @brief Simulate expensive work when heavy mode is on
 *
 * @param none
 * @return none
 */
static void burn(void) {
  if (!heavy)
    return;
  float x = 0.0f;
  for (int i = 0; i < HEAVY_LOOPS; ++i)
    x += sqrtf((float)i);
  sink = x;
}

/**
 * @brief Forget every sample
 *
 * @param none
 * @return none
 */
static void reset_profiles(void) {
  prof_init(&update_prof);
  prof_init(&draw_prof);
  prof_init(&frame_prof);
}

/**
 * @brief Handle keys and run optional heavy work
 *
 * @param none
 * @return none
 */
static void update(void) {
  burn();
  if (IsKeyPressed(KEY_H))
    heavy = !heavy;
  if (IsKeyPressed(KEY_R))
    reset_profiles();
}

/**
 * @brief Draw one timed section
 *
 * @param name label
 * @param p timer
 * @param y top of the row in pixels
 * @return none
 */
static void draw_stat(const char *name, const prof_t *p, int y) {
  float avg = prof_avg(p);
  DrawText(TextFormat("%-6s avg %5.2f ms  max %5.2f ms  over %d", name, avg,
                      prof_max(p), prof_over(p, LATE_MS)),
           10, y, 16, DARKGRAY);
  DrawRectangle(10, y + 18, (int)(avg * BAR_SCALE), 8, MAROON);
}

/**
 * @brief Draw all three timers and the key hints
 *
 * @param none
 * @return none
 */
static void draw_stats(void) {
  draw_stat("update", &update_prof, 40);
  draw_stat("draw", &draw_prof, 100);
  draw_stat("frame", &frame_prof, 160);
  DrawText("H: heavy work   R: reset   Esc: quit", 10, 220, 16, GRAY);
}

/**
 * @brief Time the update
 *
 * @param none
 * @return none
 */
static void sample_update(void) {
  double t0 = GetTime();
  update();
  prof_add(&update_prof, (float)((GetTime() - t0) * 1000.0));
}

/**
 * @brief Draw one frame, timing it up to EndDrawing, which waits
 *
 * @param none
 * @return none
 */
static void sample_draw(void) {
  double t0 = GetTime();
  BeginDrawing();
  ClearBackground(RAYWHITE);
  draw_stats();
  prof_add(&draw_prof, (float)((GetTime() - t0) * 1000.0));
  EndDrawing();
}

/**
 * @brief Record the whole frame
 *
 * @param t0 frame start in seconds
 * @return none
 */
static void sample_frame(double t0) {
  prof_add(&frame_prof, (float)((GetTime() - t0) * 1000.0));
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    double t0 = GetTime();
    sample_update();
    sample_draw();
    sample_frame(t0);
  }
}

/**
 * @brief Set up the window cap and the timers
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  SetTargetFPS(60);
  reset_profiles();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x18: Profiling");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
