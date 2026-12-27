/**
 * @file game.c
 * @brief A gun that dips, swaps its magazine and rises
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
#include "reload.h"
#include "weapon.h"

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Anchor height of the gun above the bottom.
#define GUN_Y (SCREEN_H - 60)

// The weapon and the current pose.
static weapon_t gun;
static reload_pose_t pose;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Progress through the reload, 0 when not reloading
 *
 * @param none
 * @return 0..1
 */
static float reload_progress(void) {
  if (gun.state != WEAPON_RELOADING)
    return 0.0f;
  return 1.0f - gun.timer / gun.reload_time;
}

/**
 * @brief Read the fire and reload keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_R))
    weapon_reload(&gun);
  if (IsKeyPressed(KEY_SPACE))
    weapon_fire(&gun);
}

/**
 * @brief Advance the weapon one step, reloading when empty
 *
 * @param none
 * @return none
 */
static void tick(void) {
  weapon_update(&gun, TICK_DT);
  if (gun.ammo == 0)
    weapon_reload(&gun);
}

/**
 * @brief Read keys, run the fixed steps and sample the pose
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    tick();
  reload_pose(reload_progress(), &pose);
}

/**
 * @brief Draw the body, barrel and magazine
 *
 * @param x center x
 * @param y top y
 * @param body body color
 * @return none
 */
static void draw_body(float x, float y, Color body) {
  DrawRectangle((int)x - 40, (int)y, 80, 30, body);
  DrawRectangle((int)x - 6, (int)y - 26, 12, 26, body);
  if (pose.stage != RELOAD_SWAP)
    DrawRectangle((int)x - 10, (int)y + 30, 20, 14, DARKBROWN);
}

/**
 * @brief Draw the gun lowered by the pose's dip
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  float x = SCREEN_W / 2.0f;
  float y = GUN_Y + pose.dip;
  Color body = pose.stage == RELOAD_SWAP ? DARKBROWN : MAROON;
  draw_body(x, y, body);
}

/**
 * @brief Draw the ammo, the pose readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  const char *names[] = {"down", "swap", "rise"};
  DrawText(TextFormat("ammo %d / %d  %s  frame %d  dip %.0f", gun.ammo, gun.mag,
                      names[pose.stage], pose.frame, pose.dip),
           10, 10, 16, DARKGRAY);
  DrawText("Space fire  R reload  Esc quit", 10, 30, 16, GRAY);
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
 * @brief Open the window and load the weapon
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x86: Reload");
  weapon_init(&gun, 8, 0.2f, 1.5f);
  reload_pose(0.0f, &pose);
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
