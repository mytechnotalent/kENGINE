/**
 * @file game.c
 * @brief Lesson 0x9C: save a run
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
#include "save.h"

// Save file, relative to the lesson folder.
#define SAVE_PATH "kengine.sav"

// The run as it would be saved.
static save_t s;
// Result of the last key.
static const char *msg = "Ready";

/**
 * @brief Go back to a fresh run
 *
 * @param none
 * @return none
 */
static void reset_run(void) { s = (save_t){0, 1, 3}; }

/**
 * @brief Save and load on S and L
 *
 * @param none
 * @return none
 */
static void read_file_keys(void) {
  if (IsKeyPressed(KEY_S))
    msg = save_write(SAVE_PATH, &s) ? "Saved" : "Save failed";
  if (IsKeyPressed(KEY_L))
    msg = save_read(SAVE_PATH, &s) ? "Loaded" : "No valid save";
}

/**
 * @brief Change the run, keeping the score at zero or above
 *
 * @param none
 * @return none
 */
static void read_run_keys(void) {
  if (IsKeyPressed(KEY_UP))
    s.score += 10;
  if (IsKeyPressed(KEY_DOWN) && s.score >= 10)
    s.score -= 10;
  if (IsKeyPressed(KEY_R))
    reset_run();
}

/**
 * @brief Read every key
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_file_keys();
  read_run_keys();
}

/**
 * @brief Draw the run and the last result
 *
 * @param none
 * @return none
 */
static void draw_run(void) {
  DrawText("Save Game", 280, 80, 36, MAROON);
  DrawText(
      TextFormat("score %d   level %d   lives %d", s.score, s.level, s.lives),
      100, 170, 20, DARKGRAY);
  DrawText(msg, 100, 210, 20, MAROON);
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
  draw_run();
  DrawText("Up/Down score   S save   L load   R reset   Esc quit", 100, 300, 16,
           GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9C: Save");
  reset_run();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
