/**
 * @file game.c
 * @brief Lesson 0x94: menus and screens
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
#include "screen.h"
#include "raylib.h"

// The screen stack.
static screens_t screens;

/**
 * @brief Draw the title screen
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  DrawText("kENGINE", 280, 180, 48, MAROON);
  DrawText("Press Enter to play", 290, 260, 20, GRAY);
}

/**
 * @brief Draw the play screen
 *
 * @param none
 * @return none
 */
static void draw_play(void) {
  DrawRectangle(380, 200, 40, 40, MAROON);
  DrawText("P pause   G game over   Esc quit", 230, 320, 18, GRAY);
}

/**
 * @brief Draw the pause overlay on top of whatever is already drawn
 *
 * @param none
 * @return none
 */
static void draw_pause(void) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.5f));
  DrawText("PAUSED", 320, 120, 36, RAYWHITE);
  DrawText("Enter: resume   Q: quit to title", 230, 260, 18, RAYWHITE);
}

/**
 * @brief Draw the game over screen
 *
 * @param none
 * @return none
 */
static void draw_gameover(void) {
  DrawText("GAME OVER", 260, 180, 48, MAROON);
  DrawText("Enter: title", 310, 260, 20, GRAY);
}

/**
 * @brief Draw one kind of screen
 *
 * @param k kind
 * @return none
 */
static void draw_kind(screen_kind_t k) {
  static void (*const DRAW[SCREEN_COUNT])(void) = {draw_title, draw_play,
                                                   draw_pause, draw_gameover};
  if (k < SCREEN_COUNT)
    DRAW[k]();
}

/**
 * @brief Draw the top screen, and under a pause the screen below it
 *
 * @param none
 * @return none
 */
static void draw_stack(void) {
  screen_kind_t top = screen_top(&screens);
  if (top == SCREEN_PAUSE)
    draw_kind(screen_below(&screens));
  draw_kind(top);
}

/**
 * @brief Update the title screen
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  if (IsKeyPressed(KEY_ENTER))
    screen_replace(&screens, SCREEN_PLAY);
}

/**
 * @brief Update the play screen
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  if (IsKeyPressed(KEY_P))
    screen_push(&screens, SCREEN_PAUSE);
  else if (IsKeyPressed(KEY_G))
    screen_replace(&screens, SCREEN_GAMEOVER);
}

/**
 * @brief Update the pause screen
 *
 * @param none
 * @return none
 */
static void update_pause(void) {
  if (IsKeyPressed(KEY_ENTER))
    screen_pop(&screens);
  else if (IsKeyPressed(KEY_Q))
    screen_home(&screens);
}

/**
 * @brief Update the game over screen
 *
 * @param none
 * @return none
 */
static void update_gameover(void) {
  if (IsKeyPressed(KEY_ENTER))
    screen_home(&screens);
}

/**
 * @brief Update only the top screen
 *
 * @param none
 * @return none
 */
static void update(void) {
  static void (*const UPDATE[SCREEN_COUNT])(void) = {
      update_title, update_play, update_pause, update_gameover};
  UPDATE[screen_top(&screens)]();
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
  draw_stack();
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x94: Menus");
  screen_init(&screens);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
