/**
 * @file game.c
 * @brief Lesson 0x9D: load a run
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
#include "load.h"
#include "raylib.h"
#include "save.h"

// Save file, relative to the lesson folder.
#define SAVE_PATH "kengine.sav"

// The run being played.
static save_t s;
// Result of the last key.
static const char *msg = "Ready";

/**
 * @brief Save, load or start fresh
 *
 * @param none
 * @return none
 */
static void read_file_keys(void) {
  if (IsKeyPressed(KEY_S))
    msg = save_write(SAVE_PATH, &s) ? "saved" : "save failed";
  if (IsKeyPressed(KEY_L))
    msg = load_status_name(load_game(&s, SAVE_PATH));
  if (IsKeyPressed(KEY_R))
    load_defaults(&s), msg = "fresh run";
}

/**
 * @brief Read every key
 *
 * @param none
 * @return none
 */
static void update(void) {
  read_file_keys();
  if (IsKeyPressed(KEY_UP))
    s.score += 10;
}

/**
 * @brief Draw the run and the last result
 *
 * @param none
 * @return none
 */
static void draw_run(void) {
  DrawText("Load Game", 280, 80, 36, MAROON);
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
  DrawText("Up score   S save   L load   R fresh run   Esc quit", 100, 300, 16,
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9D: Load");
  load_defaults(&s);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
