/**
 * @file game.c
 * @brief An interactive log console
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
#include "log.h"
#include "raylib.h"

// Lines shown on screen.
#define VISIBLE 17

// Counter for generated messages.
static int message_no;

/**
 * @brief Color for a log level
 *
 * @param level severity
 * @return display color
 */
static Color level_color(log_severity_t level) {
  if (level == SEV_ERROR)
    return RED;
  if (level == SEV_WARN)
    return ORANGE;
  return DARKGRAY;
}

/**
 * @brief Store one generated message
 *
 * @param level severity
 * @param name short name
 * @return none
 */
static void add(log_severity_t level, const char *name) {
  log_add(level, TextFormat("%s message %d", name, ++message_no));
}

/**
 * @brief Read the three message keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  static const int keys[] = {KEY_ONE, KEY_TWO, KEY_THREE};
  static const log_severity_t levels[] = {SEV_INFO, SEV_WARN, SEV_ERROR};
  for (int i = 0; i < 3; ++i)
    if (IsKeyPressed(keys[i]))
      add(levels[i], TextFormat("level %d", i));
}

/**
 * @brief Handle message, filter and clear keys
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_keys();
  if (IsKeyPressed(KEY_F))
    log_set_min((log_severity_t)((log_min() + 1) % SEV_COUNT));
  if (IsKeyPressed(KEY_R))
    log_clear();
}

/**
 * @brief Draw the newest messages that fit, newest last
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  int first = log_count() > VISIBLE ? log_count() - VISIBLE : 0;
  for (int i = first; i < log_count(); ++i) {
    const log_line_t *l = log_at(i);
    DrawText(l->text, 10, 60 + (i - first) * 20, 16, level_color(l->level));
  }
}

/**
 * @brief Draw the statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("stored: %d / %d   min level: %d", log_count(), LOG_LINES,
                      (int)log_min()),
           10, 10, 16, DARKGRAY);
  DrawText("1/2/3: info/warn/error   F: filter   R: clear", 10, 30, 16, GRAY);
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
  draw_lines();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x13: Logging");
  SetTargetFPS(60);
  log_init();
  loop();
  CloseWindow();
  return 0;
}
