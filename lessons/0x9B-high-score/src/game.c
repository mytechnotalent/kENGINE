/**
 * @file game.c
 * @brief High-score table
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
#include "highscore.h"
#include "raylib.h"

// The table.
static highscores_t h;
// Next score to add.
static int next_score = 100;

/**
 * @brief Read the add key
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE)) {
    highscore_add(&h, "AAA", next_score);
    next_score += 100;
  }
  if (IsKeyPressed(KEY_C))
    highscore_init(&h);
}

/**
 * @brief Update the loop
 *
 * @param none
 * @return none
 */
static void update(void) { read_keys(); }

/**
 * @brief Draw one entry
 *
 * @param i index
 * @return none
 */
static void draw_entry(int i) {
  DrawText(highscore_name(&h, i), 260, 140 + i * 30, 20, DARKGRAY);
  DrawText(TextFormat("%d", highscore_score(&h, i)), 420, 140 + i * 30, 20,
           MAROON);
}

/**
 * @brief Draw the table
 *
 * @param none
 * @return none
 */
static void draw_table(void) {
  for (int i = 0; i < highscore_count(&h); ++i)
    draw_entry(i);
}

/**
 * @brief Draw the title
 *
 * @param none
 * @return none
 */
static void draw_title(void) { DrawText("High Scores", 260, 80, 36, MAROON); }

/**
 * @brief Draw the hints
 *
 * @param none
 * @return none
 */
static void draw_hints(void) {
  DrawText("Space add  C clear  Esc quit", 220, 320, 16, GRAY);
}

/**
 * @brief Draw the body
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  draw_title();
  draw_table();
  draw_hints();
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
  draw_body();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9B: High Score");
  highscore_init(&h);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
