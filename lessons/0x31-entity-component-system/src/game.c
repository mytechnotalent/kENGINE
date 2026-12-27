/**
 * @file game.c
 * @brief Spawning and culling entity particles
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
#include "ecs.h"
#include "raylib.h"
#include <stddef.h>

// Particles spawned per frame while the mouse is held.
#define BURST 8
// Speed range in pixels per second.
#define SPEED 220
// Particle radius in pixels.
#define RADIUS 4.0f

// The world.
static world_t world;

/**
 * @brief Random velocity for a particle
 *
 * @param none
 * @return velocity in pixels per second
 */
static Vector2 random_velocity(void) {
  return (Vector2){(float)GetRandomValue(-SPEED, SPEED),
                   (float)GetRandomValue(-SPEED, SPEED)};
}

/**
 * @brief Spawn one particle with position and velocity
 *
 * @param at center in screen pixels
 * @return none
 */
static void spawn_one(Vector2 at) {
  entity_t e = world_spawn(&world);
  if (e.index < 0 || !world_add(&world, e, COMP_POS | COMP_VEL))
    return;
  slot_t *s = world_get(&world, e);
  s->pos = at, s->vel = random_velocity();
}

/**
 * @brief Spawn a burst of particles
 *
 * @param at center in screen pixels
 * @return none
 */
static void spawn_burst(Vector2 at) {
  for (int i = 0; i < BURST; ++i)
    spawn_one(at);
}

/**
 * @brief Spawn, move and cull this frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsMouseButtonDown(MOUSE_BUTTON_LEFT))
    spawn_burst(GetMousePosition());
  system_move(&world, GetFrameTime());
  bounds_t box = {0, 0, (float)SCREEN_W, (float)SCREEN_H};
  system_cull(&world, &box);
}

/**
 * @brief Draw every live entity
 *
 * @param none
 * @return none
 */
static void draw_entities(void) {
  for (int i = 0; i < world.next; ++i)
    if (world.alive[i])
      DrawCircleV(world.slots[i].pos, RADIUS, MAROON);
}

/**
 * @brief Draw the statistics and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(
      TextFormat("entities %d   free %d", world.live_count, world.free_count),
      10, 10, 16, DARKGRAY);
  DrawText("hold click to spawn   Esc: quit", 10, 30, 16, GRAY);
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
  draw_entities();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x31: ECS");
  world_init(&world);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
