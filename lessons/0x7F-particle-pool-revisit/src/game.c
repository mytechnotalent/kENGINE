/**
 * @file game.c
 * @brief A pool fountain drawn with the shape switch
 * @author Kevin Thomas
@date 2026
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
#include "pshape.h"
#include "psys.h"
#include "trail.h"
#include "raylib.h"

// Emission rate per second.
#define RATE 120.0f
// Gravity and drag.
#define GRAVITY 220.0f
#define DRAG 0.6f
// Least distance between trail points, and the ribbon width.
#define TRAIL_STEP 8.0f
#define TRAIL_W 10.0f

// The particle system.
static psys_t pool;
// Random generator.
static rng_t rng;
// The emitter.
static emitter_t em = {{400, 320}, SHAPE_POINT, {80, 40},
                       220.0f,     0.7f,        {0, -1}};
// Path of the source while it follows the mouse.
static trail_t trail;
static bool follow;
// Drawing kind.
static pshape_t shape = PS_POINT;

/**
 * @brief Emit and simulate one frame
 *
 * @param dt seconds
 * @return none
 */
static void simulate(float dt) {
  psys_emit(&pool, RATE, dt, &em, &rng);
  psys_update(&pool, dt, (Vector2){0, GRAVITY}, DRAG);
}

/**
 * @brief Read the shape keys
 *
 * @param none
 * @return none
 */
static void read_shape(void) {
  if (IsKeyPressed(KEY_ONE))
    shape = PS_POINT;
  if (IsKeyPressed(KEY_TWO))
    shape = PS_STREAK;
  if (IsKeyPressed(KEY_THREE))
    shape = PS_RING;
}

/**
 * @brief Let the source follow the mouse and remember its path
 *
 * @param none
 * @return none
 */
static void move_source(void) {
  if (IsKeyPressed(KEY_M)) {
    follow = !follow;
    trail_init(&trail);
  }
  if (follow)
    em.pos = GetMousePosition(), trail_push_if(&trail, em.pos, TRAIL_STEP);
}

/**
 * @brief Advance one frame: source, simulation and keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  move_source();
  simulate(dt);
  read_shape();
}

/**
 * @brief Draw a pose with the primitive its shape needs
 *
 * @param shape drawing kind
 * @param d pose
 * @param c color
 * @return none
 */
static void draw_pose(pshape_t shape, pdraw_t d, Color c) {
  if (shape == PS_STREAK)
    DrawLineEx(d.a, d.b, d.radius, c);
  else if (shape == PS_RING)
    DrawCircleLines((int)d.a.x, (int)d.a.y, d.radius, c);
  else
    DrawCircleV(d.a, d.radius, c);
}

/**
 * @brief Draw one particle with the current shape
 *
 * @param q particle
 * @return none
 */
static void draw_one(const psys_particle_t *q) {
  pdraw_t d = shape_of(shape, q->pos, q->vel, 8.0f, q->life / q->max);
  draw_pose(shape, d, Fade(MAROON, d.alpha));
}

/**
 * @brief Draw every live particle
 *
 * @param none
 * @return none
 */
static void draw_all(void) {
  for (int i = 0; i < pool.live; ++i)
    draw_one(&pool.parts[i]);
}

/**
 * @brief Draw the ribbon behind the source
 *
 * @param none
 * @return none
 */
static void draw_trail(void) {
  seg_t segs[TRAIL_MAX];
  int n = trail_segments(&trail, segs, TRAIL_MAX);
  for (int i = 0; i < n; ++i)
    DrawLineEx(segs[i].p0, segs[i].p1, TRAIL_W * segs[i].alpha,
               Fade(DARKBLUE, segs[i].alpha));
}

/**
 * @brief Draw the counters and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("live %d / %d", pool.live, PSYS_MAX), 10, 10, 16,
           DARKGRAY);
  DrawText("1 point  2 streak  3 ring  M follow mouse  Esc quit", 10, 30, 16,
           GRAY);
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
  draw_trail();
  draw_all();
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
 * @brief Open the window and start the pool
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7F: Pool Revisit");
  psys_init(&pool), trail_init(&trail);
  rng_seed(&rng, 1);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
