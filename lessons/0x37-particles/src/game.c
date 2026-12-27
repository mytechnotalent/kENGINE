/**
 * @file game.c
 * @brief A fountain of particles under the mouse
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "game.h"
#include "particles.h"
#include "raylib.h"

// Lifetime in seconds.
#define LIFE 1.2f
// Particles emitted per second.
#define RATE 120.0f
// Downward acceleration.
#define GRAVITY 300.0f
// Fraction of velocity lost per second.
#define DRAG 0.4f

// The pool.
static pool_t pool;
// Seconds since the last emission.
static float emit_timer;

/**
 * @brief Build one particle
 *
 * @param at position
 * @param vel velocity
 * @param size radius
 * @return particle
 */
static particle_t make_particle(Vector2 at, Vector2 vel, float size) {
  return (particle_t){at, vel, LIFE, LIFE, size, MAROON, false};
}

/**
 * @brief Build one random particle at a position
 *
 * @param at center in screen pixels
 * @return particle
 */
static particle_t random_particle(Vector2 at) {
  Vector2 vel = {(float)GetRandomValue(-80, 80),
                 (float)GetRandomValue(-220, -60)};
  return make_particle(at, vel, (float)GetRandomValue(2, 6));
}

/**
 * @brief Spawn one particle
 *
 * @param at center in screen pixels
 * @return none
 */
static void spawn_one(Vector2 at) { pool_spawn(&pool, random_particle(at)); }

/**
 * @brief Emit particles at a steady rate
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_emit(float dt) {
  emit_timer += dt;
  while (emit_timer >= 1.0f / RATE) {
    emit_timer -= 1.0f / RATE;
    spawn_one(GetMousePosition());
  }
}

/**
 * @brief Emit, age and clear
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  update_emit(dt);
  pool_update(&pool, dt, (Vector2){0, GRAVITY}, DRAG);
  if (IsKeyPressed(KEY_R))
    pool_init(&pool);
}

/**
 * @brief Draw the particle count and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("particles %d / %d", pool_live(&pool), PART_MAX), 10, 10,
           16, DARKGRAY);
  DrawText("move the mouse   R clear   Esc quit", 10, 30, 16, GRAY);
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
  pool_draw(&pool);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x37: Particles");
  pool_init(&pool);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
