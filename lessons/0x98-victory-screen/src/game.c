/**
 * @file game.c
 * @brief Lesson 0x98: victory screen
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
#include "result.h"
#include "scene.h"
#include "screen.h"

// The run being played.
static gamestate_t g;
// Which screen is showing, from 0x94.
static screens_t screens;
// Difficulty picked on the title screen.
static difficulty_t choice;

/**
 * @brief Read the movement keys
 *
 * @param none
 * @return direction, -1 to 1 per axis
 */
static Vector2 read_dir(void) {
  return (Vector2){(float)(IsKeyDown(KEY_D) - IsKeyDown(KEY_A)),
                   (float)(IsKeyDown(KEY_S) - IsKeyDown(KEY_W))};
}

/**
 * @brief Start a run at the chosen difficulty
 *
 * @param none
 * @return none
 */
static void start_run(void) {
  gamestate_init(&g, diff_level(&choice));
  screen_replace(&screens, SCREEN_PLAY);
}

/**
 * @brief Move the difficulty choice, wrapping at both ends
 *
 * @param step 1 for the next level, DIFF_COUNT - 1 for the previous
 * @return none
 */
static void choose(int step) {
  int level = ((int)diff_level(&choice) + step) % DIFF_COUNT;
  diff_set(&choice, (diff_t)level);
}

/**
 * @brief Choose a difficulty and start a run
 *
 * @param none
 * @return none
 */
static void update_title(void) {
  if (IsKeyPressed(KEY_RIGHT))
    choose(1);
  if (IsKeyPressed(KEY_LEFT))
    choose(DIFF_COUNT - 1);
  if (IsKeyPressed(KEY_ENTER))
    start_run();
}

/**
 * @brief Play one frame and leave when the run ends
 *
 * @param none
 * @return none
 */
static void update_play(void) {
  gamestate_move(&g, read_dir(), GetFrameTime());
  if (IsKeyPressed(KEY_SPACE))
    gamestate_fire(&g);
  gamestate_update(&g, GetFrameTime());
  if (gamestate_over(&g))
    screen_replace(&screens, SCREEN_GAMEOVER);
}

/**
 * @brief Restart at the same difficulty, or go back to the title
 *
 * @param none
 * @return none
 */
static void update_gameover(void) {
  if (IsKeyPressed(KEY_ENTER))
    start_run();
  if (IsKeyPressed(KEY_T))
    screen_home(&screens);
}

/**
 * @brief Update only the screen on top
 *
 * @param none
 * @return none
 */
static void update(void) {
  if (screen_top(&screens) == SCREEN_TITLE)
    update_title();
  else if (screen_top(&screens) == SCREEN_PLAY)
    update_play();
  else
    update_gameover();
}

/**
 * @brief Draw the title screen with the chosen difficulty
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  DrawText("kENGINE", 300, 120, 48, MAROON);
  DrawText(TextFormat("< %s >", diff_name(diff_level(&choice))), 345, 200, 24,
           DARKBLUE);
  DrawText("Left/Right difficulty   Enter play   Esc quit", 210, 260, 18, GRAY);
}

/**
 * @brief Draw one centered line of text
 *
 * @param text line
 * @param y top
 * @param size font size
 * @param c color
 * @return none
 */
static void centered(const char *text, int y, int size, Color c) {
  DrawText(text, (SCREEN_W - MeasureText(text, size)) / 2, y, size, c);
}

/**
 * @brief Draw the end screen from the result
 *
 * @param none
 * @return none
 */
static void draw_gameover(void) {
  result_t r = result_from(&g);
  centered(result_title(r), 120, 48, result_won(r) ? DARKGREEN : MAROON);
  centered(TextFormat("score %d", result_score(r)), 190, 24, DARKGRAY);
  centered(TextFormat("lives left %d", r.lives), 220, 24, DARKGRAY);
  centered("Enter: play again   T: title   Esc quit", 270, 18, GRAY);
}

/**
 * @brief Draw the screen on top
 *
 * @param none
 * @return none
 */
static void draw_top(void) {
  if (screen_top(&screens) == SCREEN_TITLE)
    draw_title();
  else
    scene_draw(&g);
  if (screen_top(&screens) == SCREEN_GAMEOVER)
    draw_gameover();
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
  draw_top();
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
 * @brief Show the title screen with normal selected
 *
 * @param none
 * @return none
 */
static void setup(void) {
  screen_init(&screens);
  diff_init(&choice);
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x98: Victory");
  setup();
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
