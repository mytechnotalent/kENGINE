/**
 * @file game.c
 * @brief The Lesson 0xBB demo window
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

#include "content.h"
#include "content_load.h"
#include "game.h"
#include "pipeline_doc.h"
#include "raylib.h"

// Title shown at the top of the window.
#define TITLE "Document the Pipeline"
// Key help shown at the bottom.
#define KEYS "R run again  Esc quit"

// Content file, relative to the lesson folder.
#define CONTENT_PATH "assets/content.txt"

// The table and the report of the last run.
static content_table_t table;
static pipeline_report_t report;

/**
 * @brief Read the file and run every step
 *
 * @param none
 * @return none
 */
static void run(void) {
  char text[CONTENT_FILE_MAX];
  bool read = content_read_file(CONTENT_PATH, text, sizeof(text));
  report = pipeline_run(&table, read ? text : NULL);
}

/**
 * @brief Run again when R is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (IsKeyPressed(KEY_R))
    run();
}

/**
 * @brief Draw one step
 *
 * @param i step index
 * @return none
 */
static void draw_step(int i) {
  int y = 100 + i * 34;
  DrawText(TextFormat("%d  %s", i + 1, pipeline_step_name(i)), 40, y, 20,
           DARKGRAY);
  DrawText(report.done[i] ? "done" : "stopped", 220, y, 20,
           report.done[i] ? DARKGREEN : MAROON);
}

/**
 * @brief Draw one number with its label
 *
 * @param i position in the list
 * @param label label
 * @param n number
 * @return none
 */
static void draw_count(int i, const char *label, int n) {
  int x = 40 + i / 4 * 300, y = 260 + i % 4 * 28;
  DrawText(TextFormat("%s: %d", label, n), x, y, 20, DARKGRAY);
}

/**
 * @brief Draw the numbers of the run
 *
 * @param none
 * @return none
 */
static void draw_counts(void) {
  draw_count(0, "items", report.items);
  draw_count(1, "enemies", report.enemies);
  draw_count(2, "weapons", report.weapons);
  draw_count(3, "levels", report.levels);
  draw_count(4, "converted", report.converted);
  draw_count(5, "bundle bytes", (int)report.bytes);
}

/**
 * @brief Draw every step and the numbers
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  for (int i = 0; i < pipeline_step_count(); ++i)
    draw_step(i);
  draw_counts();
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
  DrawText(TITLE, 40, 24, 36, MAROON);
  draw_body();
  DrawText(KEYS, 40, 416, 16, GRAY);
  EndDrawing();
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  SetTargetFPS(60);
  while (!WindowShouldClose()) {
    update();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBB");
  run();
  loop();
  CloseWindow();
  return 0;
}
