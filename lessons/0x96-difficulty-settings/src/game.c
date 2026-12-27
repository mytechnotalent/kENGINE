/**
 * @file game.c
 * @brief Picking a difficulty and seeing its effects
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
#include "diff.h"
#include "raylib.h"

// The difficulty.
static difficulty_t diff;
// Whether the player confirmed the choice.
static bool confirmed;

/**
 * @brief Draw the three level buttons
 *
 * @param none
 * @return none
 */
static void draw_levels(void) {
  for (int i = 0; i < DIFF_COUNT; ++i) {
    Color c = i == (int)diff.level ? MAROON : LIGHTGRAY;
    DrawRectangle(100 + i * 200, 180, 160, 60, c);
    DrawText(diff_name((diff_t)i), 130 + i * 200, 200, 24, RAYWHITE);
  }
}

/**
 * @brief Draw the multipliers for the selected level
 *
 * @param s stats row
 * @return none
 */
static void draw_enemy_stats(const diff_stats_t *s) {
  DrawText(TextFormat("enemy hp x%.1f  speed x%.1f  damage x%.1f", s->enemy_hp,
                      s->enemy_speed, s->enemy_damage),
           100, 280, 18, DARKGRAY);
}

/**
 * @brief Draw the player multipliers for the selected level
 *
 * @param s stats row
 * @return none
 */
static void draw_player_stats(const diff_stats_t *s) {
  DrawText(TextFormat("player hp x%.1f  ammo x%.1f  lives %d", s->player_hp,
                      s->ammo, s->lives),
           100, 310, 18, DARKGRAY);
}

/**
 * @brief Draw both rows of numbers
 *
 * @param none
 * @return none
 */
static void draw_stats(void) {
  const diff_stats_t *s = diff_stats(&diff);
  draw_enemy_stats(s);
  draw_player_stats(s);
}

/**
 * @brief Draw the confirmed level and the hints
 *
 * @param none
 * @return none
 */
static void draw_hud(void) {
  DrawText("Left/Right: choose   Enter: confirm   Esc quit", 100, 360, 18,
           GRAY);
  if (confirmed)
    DrawText(TextFormat("Confirmed: %s", diff_name(diff_level(&diff))), 100,
             390, 18, MAROON);
}

/**
 * @brief Draw the title
 *
 * @param none
 * @return none
 */
static void draw_title(void) { DrawText("Difficulty", 300, 100, 36, MAROON); }

/**
 * @brief Draw everything inside the window
 *
 * @param none
 * @return none
 */
static void draw_body(void) {
  draw_title();
  draw_levels();
  draw_stats();
  draw_hud();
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
 * @brief Select the level before the current one, wrapping
 *
 * @param none
 * @return none
 */
static void select_previous(void) {
  int level = (int)diff_level(&diff);
  diff_set(&diff, (diff_t)((level + DIFF_COUNT - 1) % DIFF_COUNT));
}

/**
 * @brief Read the selection and confirm keys
 *
 * @param none
 * @return none
 */
static void read_keys(void) {
  if (IsKeyPressed(KEY_RIGHT))
    diff_next(&diff), confirmed = false;
  if (IsKeyPressed(KEY_LEFT))
    select_previous(), confirmed = false;
  if (IsKeyPressed(KEY_ENTER))
    confirmed = true;
}

/**
 * @brief Run the game loop until the window closes
 *
 * @param none
 * @return none
 */
static void loop(void) {
  while (!WindowShouldClose()) {
    read_keys();
    draw();
  }
}

int game_run(void) {
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x96: Difficulty");
  diff_init(&diff);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
