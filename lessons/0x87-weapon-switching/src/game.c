/**
 * @file game.c
 * @brief Two weapons, one active, each keeping its ammo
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
#include "arsenal.h"
#include "ticker.h"
#include "raylib.h"
#include "weapon.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Anchor height of the gun above the bottom.
#define GUN_Y (SCREEN_H - 60)
// HUD slot geometry.
#define SLOT_W 180
#define SLOT_Y 60

// The arsenal.
static arsenal_t arsenal;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Number keys select a slot and Q cycles
 *
 * @param none
 * @return none
 */
static void read_switch(void) {
  if (IsKeyPressed(KEY_ONE))
    arsenal_select(&arsenal, 0);
  if (IsKeyPressed(KEY_TWO))
    arsenal_select(&arsenal, 1);
  if (IsKeyPressed(KEY_Q))
    arsenal_next(&arsenal);
}

/**
 * @brief Fire and reload keys on the active weapon
 *
 * @param none
 * @return none
 */
static void read_actions(void) {
  weapon_t *w = arsenal_active(&arsenal);
  if (w && IsKeyPressed(KEY_SPACE))
    weapon_fire(w);
  if (w && IsKeyPressed(KEY_R))
    weapon_reload(w);
}

/**
 * @brief Switch, act and tick every weapon
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_switch();
  read_actions();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    arsenal_update(&arsenal, TICK_DT);
}

/**
 * @brief Draw the gun's body and barrel
 *
 * @param p anchor position
 * @param c body color
 * @return none
 */
static void draw_body(Vector2 p, Color c) {
  DrawRectangle((int)p.x - 40, (int)p.y, 80, 30, c);
  DrawRectangle((int)p.x - 6, (int)p.y - 26, 12, 26, c);
}

/**
 * @brief Draw the muzzle flash while firing
 *
 * @param p anchor position
 * @return none
 */
static void draw_flash(Vector2 p) {
  if (arsenal_active(&arsenal)->state == WEAPON_FIRING)
    DrawCircle((int)p.x, (int)p.y - 32, 6.0f, YELLOW);
}

/**
 * @brief Draw the active gun in its slot's color
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  if (arsenal.active < 0)
    return;
  Color c = arsenal.active == 0 ? MAROON : DARKGREEN;
  Vector2 p = {SCREEN_W / 2.0f, GUN_Y};
  draw_body(p, c);
  draw_flash(p);
}

/**
 * @brief Draw one owned slot box with its ammo
 *
 * @param i slot index
 * @return none
 */
static void draw_slot(int i) {
  Color c = i == arsenal.active ? MAROON : LIGHTGRAY;
  int x = 10 + i * SLOT_W;
  DrawRectangle(x, SLOT_Y, SLOT_W - 10, 40, c);
  DrawText(TextFormat("%d  ammo %d", i + 1, weapon_ammo(&arsenal.slots[i])),
           x + 8, SLOT_Y + 12, 16, RAYWHITE);
}

/**
 * @brief Draw one box per owned slot
 *
 * @param none
 * @return none
 */
static void draw_slots(void) {
  for (int i = 0; i < ARSENAL_MAX; ++i)
    if (arsenal.owned[i])
      draw_slot(i);
}

/**
 * @brief Draw the slots and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_slots();
  DrawText("1/2 select  Q cycle  Space fire  R reload  Esc quit", 10, 10, 16,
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
  draw_gun();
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
 * @brief Fill the arsenal with two weapons
 *
 * @param none
 * @return none
 */
static void setup(void) {
  weapon_t pistol, shotgun;
  arsenal_init(&arsenal);
  weapon_init(&pistol, 12, 0.15f, 1.0f);
  weapon_init(&shotgun, 6, 0.7f, 1.6f);
  arsenal_add(&arsenal, 0, &pistol);
  arsenal_add(&arsenal, 1, &shotgun);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x87: Switching");
  setup();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
