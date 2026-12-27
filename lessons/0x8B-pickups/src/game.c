/**
 * @file game.c
 * @brief Walking over health, armor and ammo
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
#include "pickup.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Player speed in pixels per second.
#define SPEED 200.0f
// Pickups in the demo.
#define N 4

// The player, its position and the pickups.
static player_t pl;
static Vector2 at;
static pickup_t items[N];

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Place the player and the pickups
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player_init(&pl, 50);
  at = (Vector2){100, 200};
  items[0] = pickup_make((Vector2){300, 120}, PICK_HEALTH, 20.0f, 2.0f);
  items[1] = pickup_make((Vector2){300, 300}, PICK_ARMOR, 25.0f, 2.0f);
  items[2] = pickup_make((Vector2){500, 120}, PICK_AMMO, 8.0f, 2.0f);
  items[3] = pickup_make((Vector2){500, 300}, PICK_HEALTH, 50.0f, 0.0f);
}

/**
 * @brief Move the player with the keys, inside the window
 *
 * @param none
 * @return none
 */
static void move_player(void) {
  Vector2 d = {(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
               (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
  at.x = Clamp(at.x + d.x * SPEED * TICK_DT, 8.0f, SCREEN_W - 8.0f);
  at.y = Clamp(at.y + d.y * SPEED * TICK_DT, 8.0f, SCREEN_H - 8.0f);
}

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    health_damage(&pl.health, 15.0f);
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Move and touch every pickup for one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  move_player();
  for (int i = 0; i < N; ++i)
    pickup_update(&items[i], &pl, at, TICK_DT);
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
 * @brief Color for a pickup kind
 *
 * @param kind kind
 * @return color
 */
static Color kind_color(pick_kind_t kind) {
  if (kind == PICK_HEALTH)
    return MAROON;
  return kind == PICK_ARMOR ? DARKBLUE : GOLD;
}

/**
 * @brief Draw one pickup when visible
 *
 * @param p pickup
 * @return none
 */
static void draw_pickup(const pickup_t *p) {
  if (!pickup_visible(p))
    return;
  DrawRectangle((int)p->pos.x - 6, (int)p->pos.y - 6, 12, 12,
                kind_color(p->kind));
  if (p->respawn > 0.0f)
    DrawCircleLines((int)p->pos.x, (int)p->pos.y, 10.0f, LIGHTGRAY);
}

/**
 * @brief Draw every pickup
 *
 * @param none
 * @return none
 */
static void draw_pickups(void) {
  for (int i = 0; i < N; ++i)
    draw_pickup(&items[i]);
}

/**
 * @brief Draw the player square
 *
 * @param none
 * @return none
 */
static void draw_player(void) {
  DrawRectangle((int)at.x - 8, (int)at.y - 8, 16, 16, ORANGE);
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("hp %.0f  armor %.0f  ammo %d", pl.health.hp,
                      pl.health.armor, pl.ammo),
           10, 10, 16, DARKGRAY);
  DrawText("WASD move   Space: hurt 15   R: reset   Esc quit", 10, 30, 16,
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
  draw_player();
  draw_pickups();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8B: Pickups");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
