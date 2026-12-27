/**
 * @file game.c
 * @brief A gun you can fire and reload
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
#include "ticker.h"
#include "raylib.h"
#include "weapon.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Magazine size and timings.
#define MAG 8
#define FIRE_TIME 0.18f
#define RELOAD_TIME 1.2f
// Gun drawing size in pixels.
#define GUN_W 120
#define GUN_H 40
// How far a shot lifts the gun, in pixels.
#define KICK_PX 12
// Recoil decay per second.
#define KICK_DECAY 8.0f

// The weapon.
static weapon_t gun;
// Recoil amount, 1 right after a shot.
static float kick;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Read the trigger and reload keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  bool trigger = IsKeyDown(KEY_SPACE) || IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  if (trigger && weapon_fire(&gun))
    kick = 1.0f;
  if (IsKeyPressed(KEY_R))
    weapon_reload(&gun);
}

/**
 * @brief Advance the weapon and decay the recoil one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  weapon_update(&gun, TICK_DT);
  kick = fmaxf(0.0f, kick - TICK_DT * KICK_DECAY);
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
 * @brief Draw the gun body and the muzzle flash
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  int cx = SCREEN_W / 2, left = cx - GUN_W / 2;
  int y = SCREEN_H - GUN_H - (int)(kick * KICK_PX);
  DrawRectangle(left, y, GUN_W, GUN_H + KICK_PX, MAROON);
  DrawRectangle(cx - 10, y - 28, 20, 28, MAROON);
  if (gun.state == WEAPON_FIRING)
    DrawCircle(cx, y - 34, 6.0f + kick * 10.0f, YELLOW);
}

/**
 * @brief Draw the ammo, the state and the reload bar
 *
 * @param none
 * @return none
 */
/**
 * @brief Draw the reload progress bar while reloading
 *
 * @param none
 * @return none
 */
static void draw_reload_bar(void) {
  if (gun.state != WEAPON_RELOADING)
    return;
  float done = 1.0f - gun.timer / gun.reload_time;
  DrawRectangle(10, 52, (int)(200 * done), 6, MAROON);
}

/**
 * @brief Draw the ammo, the state and the reload bar
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"ready", "firing", "reloading"};
  DrawText(TextFormat("ammo %d / %d  %s", weapon_ammo(&gun), gun.mag,
                      names[gun.state]),
           10, 10, 16, DARKGRAY);
  DrawText("Space / click fire  R reload  Esc quit", 10, 30, 16, GRAY);
  draw_reload_bar();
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

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x81: Weapon");
  weapon_init(&gun, MAG, FIRE_TIME, RELOAD_TIME);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
