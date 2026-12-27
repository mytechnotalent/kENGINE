/**
 * @file game.c
 * @brief A window configured from a file and the command line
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
#include "config.h"
#include "raylib.h"
#include "raymath.h"

// Config file, relative to the lesson folder.
#define CONFIG_PATH "kengine.cfg"
// Player square size in pixels.
#define PLAYER_SIZE 32.0f
// Half the player size.
#define HALF (PLAYER_SIZE / 2.0f)

// Loaded settings.
static config_t cfg;
// Player center in screen pixels.
static Vector2 player;

/**
 * @brief Center the player in the window
 *
 * @param none
 * @return none
 */
static void reset(void) {
  player = (Vector2){(float)GetScreenWidth() / 2.0f,
                     (float)GetScreenHeight() / 2.0f};
}

/**
 * @brief Apply one movement step and keep the player inside
 *
 * @param dx horizontal direction
 * @param dy vertical direction
 * @param dt seconds since the last frame
 * @return none
 */
static void move_player(float dx, float dy, float dt) {
  player.x = Clamp(player.x + dx * cfg.speed * dt, HALF,
                   (float)GetScreenWidth() - HALF);
  player.y = Clamp(player.y + dy * cfg.speed * dt, HALF,
                   (float)GetScreenHeight() - HALF);
}

/**
 * @brief Read the movement keys and move
 *
 * @param none
 * @return none
 */
static void update_player(void) {
  float dt = GetFrameTime();
  float dx = (float)(IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
  dx -= (float)(IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT));
  float dy = (float)(IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
  dy -= (float)(IsKeyDown(KEY_W) || IsKeyDown(KEY_UP));
  move_player(dx, dy, dt);
}

/**
 * @brief Advance one frame
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_player();
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Draw the active settings and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%dx%d  fps %d  speed %.1f", cfg.width, cfg.height,
                      cfg.fps, cfg.speed),
           10, 10, 16, DARKGRAY);
  DrawText("edit kengine.cfg or pass --width/--height/--fps/--speed", 10, 30,
           16, GRAY);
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
  DrawRectangle((int)(player.x - HALF), (int)(player.y - HALF),
                (int)PLAYER_SIZE, (int)PLAYER_SIZE, MAROON);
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
 * @brief Load settings, apply arguments and open the window
 *
 * @param argc argument count
 * @param argv argument vector
 * @return none
 */
static void setup(int argc, char **argv) {
  cfg = config_default();
  config_load(&cfg, CONFIG_PATH);
  config_args(&cfg, argc, argv);
  InitWindow(cfg.width, cfg.height, "kENGINE - Lesson 0x14: Config");
  SetTargetFPS(cfg.fps);
  reset();
}

int game_run(int argc, char **argv) {
  setup(argc, argv);
  loop();
  CloseWindow();
  return 0;
}
