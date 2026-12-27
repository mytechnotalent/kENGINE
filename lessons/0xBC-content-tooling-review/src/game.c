/**
 * @file game.c
 * @brief The Lesson 0xBC demo window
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

#include "content_load.h"
#include "game.h"
#include "raylib.h"
#include "review.h"
#include <stddef.h>

// Title shown at the top of the window.
#define TITLE "Tooling Review"
// Key help shown at the bottom.
#define KEYS "Space switch file  Esc quit"

// The two files to review; the second has a typing mistake on purpose.
static const char *const paths[] = {"assets/content.txt", "assets/broken.txt"};

// The file shown, its review and the verdict.
static int shown;
static review_t rev;
static bool passed;

/**
 * @brief Review the file that is shown
 *
 * @param none
 * @return none
 */
static void review(void) {
  char text[CONTENT_FILE_MAX];
  bool read = content_read_file(paths[shown], text, sizeof(text));
  passed = review_run(&rev, read ? text : NULL);
}

/**
 * @brief Switch files when Space is pressed
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (!IsKeyPressed(KEY_SPACE))
    return;
  shown = 1 - shown;
  review();
}

/**
 * @brief Draw one check
 *
 * @param label name of the check
 * @param ok result
 * @param y top
 * @return none
 */
static void draw_check(const char *label, bool ok, int y) {
  DrawText(label, 40, y, 20, DARKGRAY);
  DrawText(ok ? "ok" : "bad", 220, y, 20, ok ? DARKGREEN : MAROON);
}

/**
 * @brief Draw the checklist
 *
 * @param none
 * @return none
 */
static void draw_checks(void) {
  draw_check("loaded", rev.loaded, 150);
  draw_check("valid", rev.valid, 180);
  draw_check("bundled", rev.bundled, 210);
  draw_check("verdict", passed, 260);
}

/**
 * @brief Draw the file name, the checklist and the numbers
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  DrawText(paths[shown], 40, 100, 20, DARKBLUE);
  draw_checks();
  DrawText(TextFormat("rows %d  first bad line %d", rev.count, rev.bad_line),
           40, 310, 20, DARKGRAY);
  DrawText(rev.error, 40, 340, 20, DARKGRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0xBC");
  review();
  loop();
  CloseWindow();
  return 0;
}
