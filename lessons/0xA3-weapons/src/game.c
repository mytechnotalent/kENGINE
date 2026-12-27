/**
 * @file game.c
 * @brief Lesson 0xA3: draw and fire the shotgun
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
#include "raylib.h"
#include "weapon.h"

// Frame size of assets/shotgun.png, 4 frames in one row.
#define FRAME_W 512
#define FRAME_H 256

// The weapon.
static weapon_t w;
// The sheet image.
static Texture2D tex;
// Shots fired.
static int shots;

/**
 * @brief Let time pass first, then fire, so the shot is visible this frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  weapon_update(&w, GetFrameTime());
  if (IsKeyPressed(KEY_SPACE))
    weapon_fire(&w);
  if (w.firing)
    ++shots;
}

/**
 * @brief Draw the current frame at the bottom center of the screen
 *
 * @param none
 * @return none
 */
static void draw_weapon(void) {
  Rectangle from = {(float)(weapon_frame(&w) * FRAME_W), 0, FRAME_W, FRAME_H};
  Vector2 at = {(SCREEN_W - FRAME_W) / 2.0f, SCREEN_H - FRAME_H};
  DrawTextureRec(tex, from, at, WHITE);
}

/**
 * @brief Draw the state in numbers
 *
 * @param none
 * @return none
 */
static void draw_status(void) {
  DrawText(TextFormat("frame %d", weapon_frame(&w)), 20, 80, 20, DARKGRAY);
  DrawText(TextFormat("shots %d", shots), 20, 110, 20, DARKGRAY);
  DrawText(weapon_ready(&w) ? "ready" : "cooldown", 20, 140, 20, DARKGRAY);
  DrawText("Space fire   Esc quit", 20, 400, 16, GRAY);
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
  DrawText("Weapon", 20, 30, 36, MAROON);
  draw_weapon();
  draw_status();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xA3: Weapons");
  tex = LoadTexture("assets/shotgun.png");
  weapon_init(&w, 4, 2.0f), SetTargetFPS(60);
  loop();
  UnloadTexture(tex), CloseWindow();
  return 0;
}
