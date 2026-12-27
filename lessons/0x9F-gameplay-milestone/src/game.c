/**
 * @file game.c
 * @brief Lesson 0x9F: gameplay milestone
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
#include "shell.h"

// Save file, relative to the lesson folder.
#define SAVE_PATH "kengine.sav"

// The whole game.
static shell_t sh;
// Result of the last save or load.
static const char *msg = "";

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
 * @brief Run a transition when its key goes down
 *
 * @param key raylib key
 * @param go transition
 * @return none
 */
static void on_key(int key, void (*go)(shell_t *)) {
  if (IsKeyPressed(key))
    go(&sh);
}

/**
 * @brief Read the keys that move between phases; the shell ignores the ones
 * that make no sense
 *
 * @param none
 * @return none
 */
static void read_transitions(void) {
  on_key(KEY_ENTER, shell_start);
  on_key(KEY_G, shell_finish);
  on_key(KEY_T, shell_title);
  on_key(KEY_O, shell_options);
  on_key(KEY_H, shell_highscore);
  on_key(KEY_B, shell_back);
}

/**
 * @brief Read P: pause while playing, resume while paused
 *
 * @param none
 * @return none
 */
static void read_pause(void) {
  if (!IsKeyPressed(KEY_P))
    return;
  if (shell_phase(&sh) == SHELL_PLAY)
    shell_pause(&sh);
  else
    shell_resume(&sh);
}

/**
 * @brief Read the option keys, on the options screen only
 *
 * @param none
 * @return none
 */
static void read_options(void) {
  if (shell_phase(&sh) != SHELL_OPTIONS)
    return;
  if (IsKeyPressed(KEY_D))
    options_next_difficulty(&sh.options);
  if (IsKeyPressed(KEY_F))
    options_toggle_fullscreen(&sh.options), ToggleFullscreen();
}

/**
 * @brief Read the save key while paused and the continue key on the title
 *
 * @param none
 * @return none
 */
static void read_files(void) {
  if (IsKeyPressed(KEY_K) && shell_phase(&sh) == SHELL_PAUSE)
    msg = shell_save(&sh, SAVE_PATH) ? "saved" : "save failed";
  if (IsKeyPressed(KEY_C) && shell_phase(&sh) == SHELL_TITLE)
    msg = load_status_name(shell_continue(&sh, SAVE_PATH));
}

/**
 * @brief Read every key and advance the game
 *
 * @param none
 * @return none
 */
static void update(void) {
  shell_input_t in = {read_dir(), IsKeyPressed(KEY_SPACE)};
  read_transitions();
  read_pause();
  read_options();
  read_files();
  shell_update(&sh, in, GetFrameTime());
}

/**
 * @brief Name of the chosen difficulty
 *
 * @param none
 * @return text for the menus
 */
static const char *level_name(void) {
  return diff_name((diff_t)options_difficulty(&sh.options));
}

/**
 * @brief Draw the title
 *
 * @param none
 * @return none
 */
static void draw_title(void) {
  DrawText("kENGINE", 300, 120, 48, MAROON);
  DrawText(TextFormat("difficulty: %s", level_name()), 310, 200, 20, DARKGRAY);
}

/**
 * @brief Draw the options
 *
 * @param none
 * @return none
 */
static void draw_options(void) {
  DrawText("Options", 320, 80, 36, MAROON);
  DrawText(TextFormat("difficulty   %s", level_name()), 290, 170, 20, DARKGRAY);
  DrawText(options_fullscreen(&sh.options) ? "fullscreen   on"
                                           : "fullscreen   off",
           290, 200, 20, DARKGRAY);
}

/**
 * @brief Draw the high-score table
 *
 * @param none
 * @return none
 */
static void draw_scores(void) {
  DrawText("High scores", 290, 80, 36, MAROON);
  for (int i = 0; i < highscore_count(&sh.scores); ++i)
    DrawText(TextFormat("%d.  %s  %d", i + 1, highscore_name(&sh.scores, i),
                        highscore_score(&sh.scores, i)),
             310, 150 + 30 * i, 20, DARKGRAY);
}

/**
 * @brief Dim the scene and write a line across it
 *
 * @param text line
 * @return none
 */
static void draw_banner(const char *text) {
  DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(RAYWHITE, 0.6f));
  DrawText(text, (SCREEN_W - MeasureText(text, 40)) / 2, 160, 40, MAROON);
}

/**
 * @brief Draw how the run ended, from the result in 0x98
 *
 * @param none
 * @return none
 */
static void draw_result(void) {
  result_t r = result_from(&sh.game);
  draw_banner(result_title(r));
  DrawText(TextFormat("score %d   lives left %d", result_score(r), r.lives),
           290, 220, 20, DARKGRAY);
}

/**
 * @brief Draw the frozen run with the pause banner
 *
 * @param none
 * @return none
 */
static void draw_paused(void) {
  scene_draw(&sh.game);
  draw_banner("Paused");
}

/**
 * @brief Draw the finished run with its result
 *
 * @param none
 * @return none
 */
static void draw_finished(void) {
  scene_draw(&sh.game);
  draw_result();
}

/**
 * @brief Draw the running game
 *
 * @param none
 * @return none
 */
static void draw_play(void) { scene_draw(&sh.game); }

/**
 * @brief Draw the current phase from a table with one function per phase
 *
 * @param none
 * @return none
 */
static void draw_phase(void) {
  static void (*const DRAW[SHELL_COUNT])(void) = {draw_title,   draw_play,
                                                  draw_paused,  draw_finished,
                                                  draw_options, draw_scores};
  DRAW[shell_phase(&sh)]();
}

// The keys that work in each phase.
static const char *const HINTS[SHELL_COUNT] = {
    "Enter play   C continue   O options   H scores   Esc quit",
    "WASD move   Space fire   P pause   G give up",
    "P resume   K save   O options   H scores   T title",
    "Enter play again   T title   Esc quit",
    "D difficulty   F fullscreen   B back",
    "B back"};

/**
 * @brief Draw the keys that work in this phase
 *
 * @param none
 * @return none
 */
static void draw_hints(void) {
  DrawText(HINTS[shell_phase(&sh)], 260, 420, 16, MAROON);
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
  draw_phase();
  draw_hints();
  DrawText(msg, 260, 395, 16, GRAY);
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
  InitWindow(SCREEN_W, SCREEN_H, "kENGINE - Lesson 0x9F: Milestone");
  shell_init(&sh);
  SetTargetFPS(60);
  loop();
  CloseWindow();
  return 0;
}
