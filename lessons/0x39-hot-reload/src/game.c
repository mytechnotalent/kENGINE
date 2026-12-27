/**
 * @file game.c
 * @brief Reloading settings while the game runs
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
#include "settings.h"
#include "watcher.h"
#include "raylib.h"
#include "raymath.h"
#include <stddef.h>

// Settings file, relative to the lesson folder.
#define HOT_PATH "hot.cfg"

// Current settings.
static settings_t settings = {220.0f, 24.0f, {200, 48, 48, 255}};
// Watcher for the settings file.
static watcher_t watch;
// Successful reloads.
static int reloads;
// Square center.
static Vector2 sq = {400, 225};
// Square velocity.
static Vector2 sq_vel = {180, 140};

/**
 * @brief Read the settings file and apply it when it is complete
 *
 * @param none
 * @return none
 */
static void reload(void) {
  char *text = LoadFileText(HOT_PATH);
  if (text == NULL)
    return;
  reloads += settings_parse(&settings, text);
  UnloadFileText(text);
}

/**
 * @brief Reload when the file's modification time changes
 *
 * @param none
 * @return none
 */
static void poll(void) {
  if (watch_update(&watch, GetFileModTime(HOT_PATH)))
    reload();
}

/**
 * @brief Reverse a velocity and pull a coordinate inside
 *
 * @param pos coordinate
 * @param vel velocity on that axis
 * @param min smallest allowed value
 * @param max largest allowed value
 * @return none
 */
static void bounce(float *pos, float *vel, float min, float max) {
  if (*pos < min || *pos > max)
    *vel = -*vel, *pos = Clamp(*pos, min, max);
}

/**
 * @brief Move and bounce the square
 *
 * @param dt seconds since the last frame
 * @return none
 */
static void update_square(float dt) {
  sq.x += sq_vel.x * settings.speed * dt / 220.0f;
  sq.y += sq_vel.y * settings.speed * dt / 220.0f;
  bounce(&sq.x, &sq_vel.x, settings.size, SCREEN_W - settings.size);
  bounce(&sq.y, &sq_vel.y, settings.size, SCREEN_H - settings.size);
}

/**
 * @brief Move the square and poll the file
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_square(GetFrameTime());
  poll();
  if (IsKeyPressed(KEY_R))
    reload();
}

/**
 * @brief Draw the moving square
 *
 * @param none
 * @return none
 */
static void draw_square(void) {
  DrawRectangle((int)(sq.x - settings.size), (int)(sq.y - settings.size),
                (int)(settings.size * 2), (int)(settings.size * 2),
                settings.color);
}

/**
 * @brief Draw the reload count and the hint
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("reloads %d   mtime %ld", reloads, watch.last), 10, 10,
           16, DARKGRAY);
  DrawText("edit hot.cfg while it runs   R: reload now   Esc: quit", 10, 30, 16,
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
  draw_square();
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
 * @brief Open the window and start watching files
 *
 * @param none
 * @return none
 */
static void setup(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x39: Hot Reload");
  watch_init(&watch);
  reload();
  SetTargetFPS(60);
}

int game_run(void) {
  setup();
  loop();
  CloseWindow();
  return 0;
}
