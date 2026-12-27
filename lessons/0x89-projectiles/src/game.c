/**
 * @file game.c
 * @brief A projectile that falls and stops on walls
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
#include "hitscan.h"
#include "projectile.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Boxes in the demo.
#define N 3
// Launch speed in pixels per second.
#define LAUNCH 500.0f
// Seconds a stopped projectile stays on screen.
#define REST 0.5f
// Where the projectile starts.
#define START ((Vector2){40, 400})

// The boxes, the world, the projectile and its last hit.
static hs_box_t boxes[N];
static proj_world_t world;
static proj_t proj;
static hs_hit_t last_hit;
// Seconds left before the next automatic shot.
static float rest;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Build the demo boxes and the world
 *
 * @param none
 * @return none
 */
static void build(void) {
  boxes[0] = (hs_box_t){{560, 220, -1}, {620, 420, 1}, 0};
  boxes[1] = (hs_box_t){{360, 100, -1}, {420, 300, 1}, 1};
  boxes[2] = (hs_box_t){{100, 320, -1}, {260, 380, 1}, 2};
  world = (proj_world_t){boxes, N, {0, 300, 0}};
}

/**
 * @brief Aim from the start point at the mouse and launch
 *
 * @param none
 * @return none
 */
static void fire(void) {
  Vector2 d = Vector2Normalize(Vector2Subtract(GetMousePosition(), START));
  Vector3 vel = {d.x * LAUNCH, d.y * LAUNCH, 0};
  proj_init(&proj, (Vector3){START.x, START.y, 0}, vel);
  last_hit = (hs_hit_t){0};
  rest = REST;
}

/**
 * @brief Launch on Space
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    fire();
}

/**
 * @brief Count down the rest and fire again when it ends
 *
 * @param none
 * @return none
 */
static void wait_and_fire(void) {
  rest -= TICK_DT;
  if (rest <= 0.0f)
    fire();
}

/**
 * @brief Fly one step, or rest when the projectile has stopped
 *
 * @param none
 * @return none
 */
static void tick(void) {
  if (proj.alive)
    proj_update(&proj, TICK_DT, &world, &last_hit);
  else
    wait_and_fire();
}

/**
 * @brief Run the fixed steps this frame owes
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
}

/**
 * @brief Draw the boxes, highlighting the hit one
 *
 * @param none
 * @return none
 */
static void draw_boxes(void) {
  for (int i = 0; i < N; ++i)
    DrawRectangleLines((int)boxes[i].min.x, (int)boxes[i].min.y,
                       (int)(boxes[i].max.x - boxes[i].min.x),
                       (int)(boxes[i].max.y - boxes[i].min.y),
                       last_hit.hit && last_hit.id == i ? GOLD : LIGHTGRAY);
}

/**
 * @brief Draw the projectile
 *
 * @param none
 * @return none
 */
static void draw_proj(void) {
  DrawCircleV((Vector2){proj.pos.x, proj.pos.y}, 6.0f,
              proj.alive ? MAROON : DARKGRAY);
}

/**
 * @brief Draw the state readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("life %.2f  vel %.0f, %.0f  hit %d", proj.life,
                      proj.vel.x, proj.vel.y, last_hit.hit ? last_hit.id : -1),
           10, 10, 16, DARKGRAY);
  DrawText("Space: fire at the mouse   Esc quit", 10, 30, 16, GRAY);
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
  draw_boxes();
  draw_proj();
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
 * @brief Open the window, build the world and launch once
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x89: Projectiles");
  build();
  fire();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
