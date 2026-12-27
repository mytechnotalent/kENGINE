/**
 * @file game.c
 * @brief Dying, the game over screen and restarting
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
#include "life.h"
#include "raylib.h"

// Lives at the start of a game.
#define START_LIVES 3

// The life counter.
static life_t life;

/**
 * @brief Reset the player and the life counter
 *
 * @param none
 * @return none
 */
static void reset(void) { life_reset(&life, START_LIVES); }

/**
 * @brief Read the hurt and reset keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_SPACE))
    life_lose(&life);
  if (IsKeyPressed(KEY_R))
    reset();
}

/**
 * @brief Read keys and update
 *
 * @param none
 * @return none
 */
static void update(void) { read_keys(); }

/**
 * @brief Draw the life counter
 *
 * @param none
 * @return none
 */
static void draw_lives(void) {
  for (int i = 0; i < life_count(&life); ++i)
    DrawCircle(20 + i * 24, 20, 8.0f, MAROON);
}

/**
 * @brief Draw the game over screen
 *
 * @param none
 * @return none
 */
static void draw_over(void) {
  DrawText("GAME OVER", 260, 180, 48, MAROON);
  DrawText("R: restart   Esc quit", 260, 260, 20, GRAY);
}

/**
 * @brief Draw the playing screen
 *
 * @param none
 * @return none
 */
static void draw_play(void) {
  DrawRectangle(380, 200, 40, 40, MAROON);
  draw_lives();
  DrawText("Space: lose a life   R: reset   Esc quit", 170, 320, 18, GRAY);
}

/**
 * @brief Draw the game over or the playing screen
 *
 * @param none
 * @return none
 */
static void draw_scene(void) {
  if (life_over(&life))
    draw_over();
  else
    draw_play();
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
  draw_scene();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x95: Death");
  reset();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
