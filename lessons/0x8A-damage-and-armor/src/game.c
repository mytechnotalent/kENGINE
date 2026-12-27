/**
 * @file game.c
 * @brief Health and armor bars taking hits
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
#include "health.h"
#include "ticker.h"
#include "raylib.h"
#include <math.h>

// Fixed simulation step in seconds.
#define TICK_DT (1.0f / 60.0f)
// Most steps taken in one frame.
#define MAX_TICKS 5
// Bar geometry.
#define BAR_X 60
#define BAR_W 400
#define HP_Y 160
#define AR_Y 210
#define BAR_H 26
// Test hit and pickups.
#define HIT 12.0f
#define MED 10.0f
#define ARM 25.0f

// The health and a hit flash.
static health_t health;
static float flash;

// The fixed-step clock.
static ticker_t ticker = {TICK_DT, 0.0f, 0};

/**
 * @brief Reset to full health with some armor
 *
 * @param none
 * @return none
 */
static void reset(void) {
  health_init(&health, 100.0f, 50.0f, 0.5f);
  flash = 0.0f;
}

/**
 * @brief Take a test hit with a flash
 *
 * @param none
 * @return none
 */
static void hit(void) {
  health_damage(&health, HIT);
  flash = 1.0f;
}

/**
 * @brief Read the hit and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    hit();
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Read the pickup keys
 *
 * @param none
 * @return none
 */
static void read_pickups(void) {
  if (IsKeyPressed(KEY_H))
    health_heal(&health, MED);
  if (IsKeyPressed(KEY_A))
    health_add_armor(&health, ARM);
}

/**
 * @brief Read the keys and fade the flash in fixed steps
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_keys();
  read_pickups();
  int steps = ticker_update(&ticker, GetFrameTime(), MAX_TICKS);
  for (int i = 0; i < steps; ++i)
    flash = fmaxf(0.0f, flash - TICK_DT * 3.0f);
}

/**
 * @brief Draw one bar with a fill fraction
 *
 * @param y top
 * @param value current
 * @param max cap
 * @param c fill color
 * @return none
 */
static void bar(int y, float value, float max, Color c) {
  DrawRectangleLines(BAR_X, y, BAR_W, BAR_H, DARKGRAY);
  DrawRectangle(BAR_X + 2, y + 2, (int)((BAR_W - 4) * value / max), BAR_H - 4,
                c);
}

/**
 * @brief Draw the two bars
 *
 * @param none
 * @return none
 */
static void draw_bars(void) {
  DrawText("Health", BAR_X, HP_Y - 22, 18, DARKGRAY);
  DrawText("Armor", BAR_X, AR_Y - 22, 18, DARKGRAY);
  bar(HP_Y, health.hp, HEALTH_MAX, MAROON);
  bar(AR_Y, health.armor, ARMOR_MAX, DARKBLUE);
}

/**
 * @brief Draw the readings and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("hp %.0f  armor %.0f  absorb %.0f%%  %s", health.hp,
                      health.armor, health.absorb * 100.0f,
                      health_dead(&health) ? "dead" : "alive"),
           60, 280, 18, DARKGRAY);
  DrawText("Space: hit 12   H: heal 10   A: armor 25   R: reset  Esc quit", 60,
           330, 16, GRAY);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  ClearBackground(ColorLerp(RAYWHITE, RED, flash * 0.3f));
  draw_bars();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x8A: Health");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
