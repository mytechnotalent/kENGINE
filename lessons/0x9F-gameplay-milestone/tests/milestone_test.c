/**
 * @file milestone_test.c
 * @brief Whole playthroughs from title to victory and defeat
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

#include "result.h"
#include "shell.h"
#include <assert.h>
#include <raymath.h>
#include <stdio.h>
#include <string.h>

// One frame at 60 per second, and the frames in five minutes.
#define DT (1.0f / 60.0f)
#define LIMIT (60 * 60 * 5)
// Path used by the save tests.
#define PATH "build/t.sav"

/**
 * @brief Where the bot wants to shoot: the first living enemy, then the boss
 *
 * @param g run
 * @return position
 */
static Vector2 target(const gamestate_t *g) {
  for (int i = 0; i < ENEMIES; ++i)
    if (!typed_dead(&g->enemies[i]))
      return g->enemies[i].pos;
  return g->boss.pos;
}

/**
 * @brief Bot: walk within 190 pixels, back off inside 170, fire twice a second
 *
 * @param g run
 * @param frame frame number
 * @return input for the shell
 */
static shell_input_t bot(const gamestate_t *g, int frame) {
  Vector2 d = Vector2Subtract(target(g), g->player);
  float len = Vector2Length(d);
  float go = len > 190.0f ? 1.0f : (len < 170.0f ? -1.0f : 0.0f);
  return (shell_input_t){Vector2Scale(d, go), frame % 30 == 0};
}

/**
 * @brief Let the bot play until the run ends
 *
 * @param s shell
 * @param level difficulty
 * @return frames played
 */
static int play_through(shell_t *s, int level) {
  int frame = 0;
  shell_init(s);
  options_set_difficulty(&s->options, level), shell_start(s);
  for (; shell_phase(s) == SHELL_PLAY && frame < LIMIT; ++frame)
    shell_update(s, bot(&s->game, frame), DT);
  return frame;
}

/**
 * @brief Print one line about a finished run
 *
 * @param s shell
 * @param frames frames played
 * @return none
 */
static void report(const shell_t *s, int frames) {
  result_t r = result_from(&s->game);
  printf("%-6s %-7s %3d s  score %d  lives %d  shells %d\n",
         diff_name(diff_level(&s->game.diff)), result_title(r), frames / 60,
         r.score, r.lives, s->game.ammo);
}

/**
 * @brief The bot wins and its score reaches the table
 *
 * @param level difficulty
 * @return none
 */
static void check_victory(int level) {
  shell_t s;
  int frames = play_through(&s, level);
  report(&s, frames);
  assert(shell_phase(&s) == SHELL_GAMEOVER);
  assert(result_won(result_from(&s.game)));
  assert(highscore_score(&s.scores, 0) == 800);
}

/**
 * @brief A player who walks into the imp and never fires loses
 *
 * @param none
 * @return none
 */
static void test_defeat(void) {
  shell_t s;
  shell_init(&s), shell_start(&s);
  for (int i = 0; i < LIMIT && shell_phase(&s) == SHELL_PLAY; ++i)
    shell_update(&s, (shell_input_t){{1, 0.2f}, false}, DT);
  assert(shell_phase(&s) == SHELL_GAMEOVER);
  assert(strcmp(result_title(result_from(&s.game)), "Defeat") == 0);
}

/**
 * @brief Pause and save a run with some points and one life
 *
 * @param s shell
 * @return none
 */
static void save_run(shell_t *s) {
  shell_init(s), shell_start(s);
  assert(!shell_save(s, PATH));
  s->game.score = 300, s->game.life.lives = 1;
  shell_pause(s);
  assert(shell_save(s, PATH));
}

/**
 * @brief Continue brings back score and lives in a new session
 *
 * @param none
 * @return none
 */
static void test_continue(void) {
  shell_t s;
  save_run(&s);
  shell_init(&s);
  assert(shell_continue(&s, PATH) == LOAD_OK);
  assert(shell_phase(&s) == SHELL_PLAY && s.game.score == 300);
  assert(life_count(&s.game.life) == 1);
}

/**
 * @brief Without a save, continue stays on the title
 *
 * @param none
 * @return none
 */
static void test_continue_missing(void) {
  shell_t s;
  shell_init(&s);
  assert(shell_continue(&s, "build/nothing.sav") == LOAD_MISSING);
  assert(shell_phase(&s) == SHELL_TITLE);
}

int main(void) {
  check_victory(DIFF_EASY);
  check_victory(DIFF_NORMAL);
  check_victory(DIFF_HARD);
  test_defeat(), test_continue(), test_continue_missing();
  return 0;
}
