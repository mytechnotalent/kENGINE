/**
 * @file game.c
 * @brief A guard AI built from a behavior tree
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
#include "bt.h"
#include "enemy.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Sight and attack radii in pixels.
#define SIGHT 240.0f
#define RANGE 70.0f
// Player speed in pixels per second.
#define PLAYER_SPEED 260.0f
// Half the player square.
#define HALF 10.0f

// World state.
static ai_ctx_t ctx = {.player = {400, 225},
                       .home = {600, 225},
                       .sight = SIGHT,
                       .range = RANGE,
                       .action = "idle"};
// Root of the guard's behavior tree.
static bt_node_t *root;

/**
 * @brief Put the guard back home
 *
 * @param none
 * @return none
 */
static void reset(void) {
  ctx.enemy = ctx.home;
  ctx.phase = 0.0f;
  ctx.flash = 0.0f;
}

/**
 * @brief Move the player with the keys
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_player(float dt) {
  float dx = (float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A));
  float dy = (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W));
  ctx.player.x = Clamp(ctx.player.x + dx * PLAYER_SPEED * dt, HALF,
                       (float)SCREEN_W - HALF);
  ctx.player.y = Clamp(ctx.player.y + dy * PLAYER_SPEED * dt, HALF,
                       (float)SCREEN_H - HALF);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  ctx.dt = GetFrameTime();
  update_player(ctx.dt);
  bt_tick(root, &ctx);
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Draw the ranges, the player and the enemy
 *
 * @param none
 * @return none
 */
static void draw_world(void) {
  DrawCircleLines((int)ctx.enemy.x, (int)ctx.enemy.y, ctx.sight, LIGHTGRAY);
  DrawCircleLines((int)ctx.enemy.x, (int)ctx.enemy.y, ctx.range,
                  Fade(ORANGE, 0.5f));
  DrawRectangleV((Vector2){ctx.player.x - HALF, ctx.player.y - HALF},
                 (Vector2){HALF * 2, HALF * 2}, BLUE);
  DrawCircleV(ctx.enemy, 14.0f + 3.0f * sinf(ctx.flash * 12.0f), MAROON);
}

/**
 * @brief Draw the action and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("action: %s", ctx.action), 10, 10, 16, DARKGRAY);
  DrawText("WASD move   R reset   Esc quit", 10, 30, 16, GRAY);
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
  draw_world();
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
 * @brief Open the window and build the tree
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x35: Behavior Tree");
  reset();
  root = enemy_tree();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
