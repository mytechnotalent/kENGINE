/**
 * @file game.c
 * @brief Lesson 0x93: HUD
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
#include "hud.h"
#include "player.h"
#include "raylib.h"

// The player.
static player_t player;

/**
 * @brief Read the movement keys
 *
 * @param none
 * @return direction, -1 to 1 per axis
 */
static Vector2 read_dir(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Read the damage and pickup keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    player_hurt(&player, 12.0f);
  if (IsKeyPressed(KEY_H))
    player_heal(&player, 10.0f);
  if (IsKeyPressed(KEY_G))
    player_add_armor(&player, 25.0f);
}

/**
 * @brief Read the ammo key
 *
 * @param none
 * @return none
 */
static void read_ammo(void) {
  if (IsKeyPressed(KEY_F))
    player_add_ammo(&player, 5);
}

/**
 * @brief Move and read keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  player_move(&player, read_dir(), GetFrameTime());
  read_keys();
  read_ammo();
}

/**
 * @brief Draw the world, darker when health is low
 *
 * @param k brightness, 0 to 1
 * @return none
 */
static void draw_world(float k) {
  ClearBackground(hud_shade(RAYWHITE, k));
  DrawCircle(200, 150, 30.0f, hud_shade(LIGHTGRAY, k));
  DrawCircle(600, 300, 40.0f, hud_shade(LIGHTGRAY, k));
  DrawRectangleV(player.pos, (Vector2){PLAYER_SIZE, PLAYER_SIZE}, DARKBLUE);
}

/**
 * @brief Draw the status bar and crosshair at full brightness
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  crosshair_t cross = {10.0f, 4.0f, 2.0f};
  hud_status(&player.status, 10, SCREEN_H - HUD_HH - 10);
  hud_crosshair(&cross, SCREEN_W / 2, SCREEN_H / 2);
}

/**
 * @brief Draw one frame
 *
 * @param none
 * @return none
 */
static void draw(void) {
  BeginDrawing();
  draw_world(hud_health_tint(player.status.hp));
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x93: HUD");
  player_init(&player, (Vector2){400, 225});
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
