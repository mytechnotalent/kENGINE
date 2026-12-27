/**
 * @file game.c
 * @brief Frame-dependent versus time-based movement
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
#include "motion.h"
#include "shape.h"
#include "raylib.h"

/**
 * @brief A square sliding across the screen
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  float vx;    // Speed in pixels per second.
} bouncer_t;

// Square moved with the frame time.
static bouncer_t timed;
// Square moved once per frame, as if every frame took 1/60 s.
static bouncer_t naive;

/**
 * @brief Put both squares back at the left edge
 *
 * @param none
 * @return none
 */
static void bouncer_reset(void) {
  timed = (bouncer_t){{20.0f, 150.0f}, 300.0f};
  naive = (bouncer_t){{20.0f, 300.0f}, 300.0f};
}

/**
 * @brief Move a square and wrap it at the right edge
 *
 * @param b square
 * @param dx horizontal step in pixels
 * @return none
 */
static void bouncer_move(bouncer_t *b, float dx) {
  b->pos.x = motion_wrap(b->pos.x, dx, 20.0f, (float)SCREEN_W - 20.0f);
}

/**
 * @brief Advance both squares
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  bouncer_move(&timed, timed.vx * dt);
  bouncer_move(&naive, naive.vx / 60.0f);
  if (input_reset())
    bouncer_reset();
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
  shape_bouncer(timed.pos, GREEN, "time-based");
  shape_bouncer(naive.pos, RED, "frame-based");
  shape_hud(SCREEN_H - 24);
  EndDrawing();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x02: Time and Motion");
  SetTargetFPS(60);
  bouncer_reset();
  loop();
  CloseWindow();
  return 0;
}
