/**
 * @file game.c
 * @brief A fountain whose spawn shape you can change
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
#include "emitter.h"
#include "raylib.h"
#include "raymath.h"

// Particles in the pool.
#define PART_MAX 512
// Particles spawned per frame.
#define SPAWN 4
// Gravity in pixels per second squared.
#define GRAVITY 220.0f
// Particle life in seconds.
#define LIFE 1.2f

/**
 * @brief One live particle
 */
typedef struct {
  Vector2 pos; // Center.
  Vector2 vel; // Velocity.
  float life;  // Seconds left.
} part_t;

// Live particles.
static part_t parts[PART_MAX];
static int count;
// Random generator.
static rng_t rng;
// Current seed.
static uint32_t seed = 1;
// The emitter.
static emitter_t em = {{400, 320}, SHAPE_POINT, {120, 80},
                       240.0f,     0.6f,        {0, -1}};

/**
 * @brief Spawn a few particles from the emitter
 *
 * @param none
 * @return none
 */
static void spawn_particles(void) {
  for (int k = 0; k < SPAWN && count < PART_MAX; ++k) {
    spawned_t s = emit_one(&em, &rng);
    parts[count++] = (part_t){s.pos, s.vel, LIFE};
  }
}

/**
 * @brief Remove dead particles by swapping the last live one in
 *
 * @param none
 * @return none
 */
static void cull_particles(void) {
  for (int i = count - 1; i >= 0; --i)
    if (parts[i].life <= 0.0f)
      parts[i] = parts[--count];
}

/**
 * @brief Move and age every particle
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_particles(float dt) {
  for (int i = 0; i < count; ++i) {
    parts[i].vel.y += GRAVITY * dt;
    parts[i].pos = Vector2Add(parts[i].pos, Vector2Scale(parts[i].vel, dt));
    parts[i].life -= dt;
  }
  cull_particles();
}

/**
 * @brief Draw the particles
 *
 * @param none
 * @return none
 */
static void draw_particles(void) {
  for (int i = 0; i < count; ++i)
    DrawCircleV(parts[i].pos, 4.0f, Fade(MAROON, parts[i].life / LIFE));
}

/**
 * @brief Draw the box outline
 *
 * @param none
 * @return none
 */
static void draw_box(void) {
  DrawRectangleLines((int)(em.pos.x - em.size.x), (int)(em.pos.y - em.size.y),
                     (int)(2 * em.size.x), (int)(2 * em.size.y), GRAY);
}

/**
 * @brief Draw the spawn volume outline
 *
 * @param none
 * @return none
 */
static void draw_shape(void) {
  if (em.shape == SHAPE_CIRCLE)
    DrawCircleLines((int)em.pos.x, (int)em.pos.y, em.size.x, GRAY);
  else if (em.shape == SHAPE_BOX)
    draw_box();
  else
    DrawCircleLines((int)em.pos.x, (int)em.pos.y, 4.0f, GRAY);
}

/**
 * @brief Draw the counters and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("particles %d   seed %u", count, seed), 10, 10, 16,
           DARKGRAY);
  DrawText("1 point  2 circle  3 box  R reseed  Esc quit", 10, 30, 16, GRAY);
}

/**
 * @brief Read the shape keys
 *
 * @param none
 * @return none
 */
static void read_shape(void) {
  if (IsKeyPressed(KEY_ONE))
    em.shape = SHAPE_POINT;
  if (IsKeyPressed(KEY_TWO))
    em.shape = SHAPE_CIRCLE;
  if (IsKeyPressed(KEY_THREE))
    em.shape = SHAPE_BOX;
}

/**
 * @brief Read the keys and advance the simulation
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  read_shape();
  if (IsKeyPressed(KEY_R))
    rng_seed(&rng, ++seed);
  spawn_particles();
  update_particles(dt);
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
  draw_shape();
  draw_particles();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x7C: Emitters");
  rng_seed(&rng, seed);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
