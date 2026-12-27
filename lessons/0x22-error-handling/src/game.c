/**
 * @file game.c
 * @brief Showing the result of a fallible load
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
#include "error.h"
#include "raylib.h"

// Settings file, relative to the lesson folder.
#define SETTINGS_PATH "assets/settings.cfg"

// Loaded settings.
static settings_t settings = {800, 450};
// Result of the last load.
static err_t last = ERR_NONE;

/**
 * @brief Reload the settings file
 *
 * @param none
 * @return none
 */
static void reload(void) { last = settings_load(&settings, SETTINGS_PATH); }

/**
 * @brief Read the reload key
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_L))
    reload();
}

/**
 * @brief Draw a box whose size follows the settings
 *
 * @param none
 * @return none
 */
static void draw_box(void) {
  float w = (float)settings.width / 8.0f;
  float h = (float)settings.height / 8.0f;
  DrawRectangle((int)((SCREEN_W - w) / 2), 150, (int)w, (int)h, MAROON);
}

/**
 * @brief Draw the settings and the last error
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  Color c = err_ok(last) ? DARKGRAY : RED;
  DrawText(TextFormat("settings: %dx%d", settings.width, settings.height), 10,
           10, 16, DARKGRAY);
  DrawText(TextFormat("%s: %s", err_name(last), err_text(last)), 10, 30, 16, c);
  DrawText("L: reload   Esc: quit", 10, 50, 16, GRAY);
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
  draw_box();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x22: Errors");
  reload();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
