/**
 * @file game.c
 * @brief A scrollable log viewer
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
#include "textfile.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

// Log file, relative to the lesson folder.
#define LOG_PATH "assets/sample.log"
// Maximum text size in bytes.
#define TEXT_MAX 16384
// Maximum lines kept.
#define LINES_MAX 512
// Lines that fit on screen.
#define VISIBLE 17

// Whole file contents.
static char text[TEXT_MAX];
// Line starts inside text.
static char *lines[LINES_MAX];
// Number of lines.
static int line_count;
// First visible line.
static int scroll;

/**
 * @brief Read the log and split it into lines
 *
 * @param none
 * @return none
 */
static void load(void) {
  if (file_read(LOG_PATH, text, sizeof(text)) < 0)
    snprintf(text, sizeof(text), "ERROR cannot read %s", LOG_PATH);
  line_count = text_lines(text, lines, LINES_MAX);
  scroll = 0;
}

/**
 * @brief Scroll and reload
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_DOWN) && scroll < line_count - VISIBLE)
    ++scroll;
  if (IsKeyPressed(KEY_UP) && scroll > 0)
    --scroll;
  if (IsKeyPressed(KEY_R))
    load();
}

/**
 * @brief Color for a log line
 *
 * @param l line text
 * @return red for errors, orange for warnings, gray otherwise
 */
static Color line_color(const char *l) {
  if (strncmp(l, "ERROR", 5) == 0)
    return RED;
  if (strncmp(l, "WARN", 4) == 0)
    return ORANGE;
  return DARKGRAY;
}

/**
 * @brief Draw the visible lines
 *
 * @param none
 * @return none
 */
static void draw_lines(void) {
  for (int i = 0; i < VISIBLE && scroll + i < line_count; ++i) {
    const char *l = lines[scroll + i];
    DrawText(TextFormat("%03d %s", scroll + i, l), 10, 60 + i * 20, 16,
             line_color(l));
  }
}

/**
 * @brief Draw the file statistics and the key hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("%s   lines: %d   top: %d", LOG_PATH, line_count, scroll),
           10, 10, 16, DARKGRAY);
  DrawText("up/down: scroll   R: reload   Esc: quit", 10, 30, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x12: Files");
  SetTargetFPS(60);
  load();
  loop();
  CloseWindow();
  return 0;
}
