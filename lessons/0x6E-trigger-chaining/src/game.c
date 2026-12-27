/**
 * @file game.c
 * @brief Lamps lit by a timed sequence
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
#include "sequence.h"
#include "raylib.h"

// Lamps lit by the sequence.
#define LAMPS 6
// Delay between steps.
#define DELAY 0.2f

// The sequence.
static sequence_t seq;
// Lamp states.
static bool lit[LAMPS];
// Output buffer.
static int out[SEQ_MAX];
// Actions emitted this frame.
static int fired;

/**
 * @brief Light the lamps named by the emitted actions
 *
 * @param none
 * @return none
 */
static void apply(void) {
  for (int i = 0; i < fired; ++i)
    if (out[i] >= 0 && out[i] < LAMPS)
      lit[out[i]] = true;
}

/**
 * @brief Turn every lamp off
 *
 * @param none
 * @return none
 */
static void clear_lamps(void) {
  for (int i = 0; i < LAMPS; ++i)
    lit[i] = false;
}

/**
 * @brief Read the start and clear keys
 *
 * @param none
 * @return none
 */
static void update_keys(void) {
  if (IsKeyPressed(KEY_SPACE)) {
    clear_lamps();
    seq_start(&seq);
  }
  if (IsKeyPressed(KEY_R))
    clear_lamps();
}

/**
 * @brief Advance the sequence and apply its actions
 *
 * @param none
 * @return none
 */
static void update(void) {
  update_keys();
  fired = seq_update(&seq, GetFrameTime(), out, SEQ_MAX);
  apply();
}

/**
 * @brief Draw the lamp row
 *
 * @param none
 * @return none
 */
static void draw_lamps(void) {
  for (int i = 0; i < LAMPS; ++i)
    DrawRectangle(80 + i * 100, 180, 80, 80, lit[i] ? GOLD : LIGHTGRAY);
}

/**
 * @brief Draw the sequence state and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText(TextFormat("step %d / %d  %s", seq.current, seq.count,
                      seq_running(&seq) ? "running" : "idle"),
           10, 10, 20, DARKGRAY);
  DrawText("Space: run sequence  R: clear  Esc quit", 10, 40, 16, GRAY);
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
  draw_lamps();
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
 * @brief Set up the six-step sequence
 *
 * @param none
 * @return none
 */
static void game_init(void) {
  seq_init(&seq);
  for (int i = 0; i < LAMPS; ++i)
    seq_add(&seq, i, DELAY);
  SetTargetFPS(60);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x6E: Chaining");
  game_init();
  loop();
  CloseWindow();
  return 0;
}
