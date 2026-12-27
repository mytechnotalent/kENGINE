/**
 * @file game.c
 * @brief A pistol with a crosshair and a tracer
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
#include "pistol.h"
#include "ticker.h"
#include "raylib.h"
#include "raymath.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Gun drawing size in pixels.
#define GUN_W 90
#define GUN_H 34
// Recoil decay per second.
#define KICK_DECAY 10.0f
// Tracer fade per second.
#define TRACER_FADE 8.0f
// Tracer length in pixels.
#define TRACER_LEN 500.0f

// The pistol.
static pistol_t pistol;
// Recoil amount, 1 right after a shot.
static float kick;
// Tracer endpoint and its life.
static Vector2 tracer_to;
static float tracer_life;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Where the gun body sits, recoil included
 *
 * @param none
 * @return screen position
 */
static Vector2 gun_anchor(void) {
  return (Vector2){SCREEN_W / 2.0f, SCREEN_H - GUN_H + kick * 10.0f};
}

/**
 * @brief Where shots leave the barrel
 *
 * @param none
 * @return screen position
 */
static Vector2 muzzle(void) {
  Vector2 a = gun_anchor();
  return (Vector2){a.x, a.y - 28.0f};
}

/**
 * @brief Restart the tracer along the last shot
 *
 * @param none
 * @return none
 */
static void start_tracer(void) {
  kick = 1.0f;
  tracer_life = 1.0f;
  tracer_to = Vector2Add(
      muzzle(),
      Vector2Scale(pistol_shot_dir(&pistol, (Vector2){0, -1}), TRACER_LEN));
}

/**
 * @brief Fire on the trigger edge and start the tracer
 *
 * @param none
 * @return none
 */
static void shoot(void) {
  bool held = IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsKeyDown(KEY_SPACE);
  if (pistol_pull(&pistol, held))
    start_tracer();
}

/**
 * @brief Decay the recoil and the tracer
 *
 * @param dt seconds
 * @return none
 */
static void decay(float dt) {
  kick = fmaxf(0.0f, kick - dt * KICK_DECAY);
  tracer_life = fmaxf(0.0f, tracer_life - dt * TRACER_FADE);
}

/**
 * @brief Read the trigger and the reload key
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  shoot();
  if (IsKeyPressed(KEY_R))
    weapon_reload(&pistol.gun);
}

/**
 * @brief Advance the pistol and the fading visuals one step
 *
 * @param none
 * @return none
 */
static void tick(void) {
  pistol_update(&pistol, TICK_DT);
  decay(TICK_DT);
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
 * @brief Draw the shot's trace while it lives
 *
 * @param none
 * @return none
 */
static void draw_tracer(void) {
  if (tracer_life <= 0.0f)
    return;
  DrawLineEx(muzzle(), tracer_to, 2.0f, Fade(YELLOW, tracer_life));
}

/**
 * @brief Draw the crosshair at the center
 *
 * @param none
 * @return none
 */
static void draw_crosshair(void) {
  int cx = SCREEN_W / 2, cy = SCREEN_H / 2;
  DrawCircleLines(cx, cy, 6.0f, DARKGRAY);
  DrawLine(cx - 12, cy, cx - 7, cy, DARKGRAY);
  DrawLine(cx + 7, cy, cx + 12, cy, DARKGRAY);
  DrawLine(cx, cy - 12, cx, cy - 7, DARKGRAY);
  DrawLine(cx, cy + 7, cx, cy + 12, DARKGRAY);
}

/**
 * @brief Draw the gun body, slide and grip
 *
 * @param none
 * @return none
 */
static void draw_gun(void) {
  Vector2 a = gun_anchor();
  DrawRectangle((int)(a.x - GUN_W / 2.0f), (int)a.y, GUN_W, GUN_H, MAROON);
  DrawRectangle((int)a.x - 8, (int)a.y - 28, 16, 28, MAROON);
  DrawRectangle((int)a.x - 6, (int)a.y + GUN_H - 6, 24, 22, DARKBROWN);
  if (pistol.gun.state == WEAPON_FIRING)
    DrawCircleV(muzzle(), 5.0f + kick * 8.0f, YELLOW);
}

/**
 * @brief Draw the ammo, state and spread line
 *
 * @param none
 * @return none
 */
static void draw_ammo(void) {
  const char *names[] = {"ready", "firing", "reloading"};
  DrawText(TextFormat("ammo %d / %d  %s  spread %.1f deg",
                      weapon_ammo(&pistol.gun), pistol.gun.mag,
                      names[pistol.gun.state], pistol.deviation * RAD2DEG),
           10, 10, 16, DARKGRAY);
}

/**
 * @brief Draw the reload progress bar while reloading
 *
 * @param none
 * @return none
 */
static void draw_reload_bar(void) {
  if (pistol.gun.state != WEAPON_RELOADING)
    return;
  float done = 1.0f - pistol.gun.timer / pistol.gun.reload_time;
  DrawRectangle(10, 52, (int)(200 * done), 6, MAROON);
}

/**
 * @brief Draw the ammo, the state, the spread and the reload bar
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  draw_ammo();
  DrawText("Click / Space fire  R reload  Esc quit", 10, 30, 16, GRAY);
  draw_reload_bar();
}

/**
 * @brief Draw the tracer, the crosshair and the gun
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  draw_tracer();
  draw_crosshair();
  draw_gun();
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x82: Pistol");
  pistol_init(&pistol, 1);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
