/**
 * @file game.c
 * @brief Particles allocated from a bump arena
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
#include "arena.h"
#include "raylib.h"

// Arena size in bytes (1 MiB).
#define ARENA_BYTES (1024 * 1024)
// Particles spawned per frame.
#define SPAWN 8
// Particle lifetime in seconds.
#define LIFE 2.5f
// Particle radius in pixels.
#define RADIUS 3.0f

/**
 * @brief One short-lived particle
 */
typedef struct {
  Vector2 pos; // Center in screen pixels.
  Vector2 vel; // Velocity in pixels per second.
  float life;  // Seconds left.
  Color color; // Fill color.
} particle_t;

// Colors cycled by the particles.
static const Color palette[] = {MAROON, ORANGE, DARKGREEN, DARKBLUE};
// Backing memory for the arena.
static unsigned char storage[ARENA_BYTES];
// Arena holding the live particles.
static arena_t arena;
// First particle in the arena.
static particle_t *particles;
// Number of particles in the arena.
static int count;

/**
 * @brief Build one particle at the bottom edge
 *
 * @param none
 * @return new particle
 */
static particle_t make_particle(void) {
  int x = GetRandomValue(0, SCREEN_W);
  return (particle_t){
      {(float)x, (float)SCREEN_H},
      {(float)GetRandomValue(-40, 40), (float)GetRandomValue(-140, -60)},
      LIFE,
      palette[GetRandomValue(0, 3)]};
}

/**
 * @brief Clear the arena and every particle
 *
 * @param none
 * @return none
 */
static void reset(void) {
  arena_reset(&arena);
  particles = (particle_t *)arena.data;
  count = 0;
}

/**
 * @brief Allocate and start one particle
 *
 * @param none
 * @return none
 */
static void spawn_one(void) {
  particle_t *p = arena_alloc(&arena, sizeof(particle_t));
  if (p == NULL)
    return;
  *p = make_particle();
  ++count;
}

/**
 * @brief Spawn a batch of particles
 *
 * @param none
 * @return none
 */
static void spawn(void) {
  for (int i = 0; i < SPAWN; ++i)
    spawn_one();
}

/**
 * @brief Move and age every particle
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_particles(float dt) {
  for (int i = 0; i < count; ++i) {
    particles[i].pos.x += particles[i].vel.x * dt;
    particles[i].pos.y += particles[i].vel.y * dt;
    particles[i].life -= dt;
  }
}

/**
 * @brief Draw every living particle, faded by its life
 *
 * @param none
 * @return none
 */
static void draw_particles(void) {
  for (int i = 0; i < count; ++i) {
    float a = particles[i].life / LIFE;
    if (a > 0.0f)
      DrawCircleV(particles[i].pos, RADIUS, Fade(particles[i].color, a));
  }
}

/**
 * @brief Draw the arena usage and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("arena: %d / %d bytes   particles: %d",
                      (int)arena_used(&arena), (int)arena.size, count),
           10, 10, 16, DARKGRAY);
  DrawText("R: clear   Esc: quit", 10, 30, 16, GRAY);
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
  draw_particles();
  draw_hud();
  EndDrawing();
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  float dt = GetFrameTime();
  if (IsKeyPressed(KEY_R) || arena_left(&arena) < sizeof(particle_t))
    reset();
  update_particles(dt);
  spawn();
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
 * @brief Create the arena over its storage
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  arena_init(&arena, storage, sizeof(storage));
  reset();
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x0F: Arenas");
  SetTargetFPS(60);
  game_init();
  loop();
  CloseWindow();
  return 0;
}
