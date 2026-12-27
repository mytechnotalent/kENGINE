/**
 * @file shell_test.c
 * @brief Tests for the game shell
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

#include "shell.h"
#include <assert.h>
#include <string.h>

// One frame at 60 per second.
#define DT (1.0f / 60.0f)

/**
 * @brief Make a shell that is already playing
 *
 * @param s shell
 * @return none
 */
static void play(shell_t *s) {
  shell_init(s);
  shell_start(s);
  assert(shell_phase(s) == SHELL_PLAY);
}

/**
 * @brief Whether the shell is in a phase
 *
 * @param s shell
 * @param p phase
 * @return true when it is
 */
static bool at(const shell_t *s, shell_phase_t p) { return s->phase == p; }

/**
 * @brief The shell starts on the title and Enter starts a run
 *
 * @param none
 * @return none
 */
static void test_start(void) {
  shell_t s;
  shell_init(&s);
  assert(at(&s, SHELL_TITLE));
  shell_start(&s);
  assert(at(&s, SHELL_PLAY) && s.game.score == 0);
}

/**
 * @brief Starting again while playing or paused keeps the run
 *
 * @param none
 * @return none
 */
static void test_start_guard(void) {
  shell_t s;
  play(&s), s.game.score = 300;
  shell_start(&s);
  assert(at(&s, SHELL_PLAY) && s.game.score == 300);
  shell_pause(&s), shell_start(&s);
  assert(at(&s, SHELL_PAUSE) && s.game.score == 300);
}

/**
 * @brief The chosen difficulty reaches the enemies
 *
 * @param none
 * @return none
 */
static void test_difficulty(void) {
  shell_t s;
  shell_init(&s);
  options_next_difficulty(&s.options), shell_start(&s);
  assert(diff_level(&s.game.diff) == DIFF_HARD);
  assert(s.game.enemies[TYPE_GRUNT].hp > 111.0f);
}

/**
 * @brief Pausing freezes the run and resuming continues it
 *
 * @param none
 * @return none
 */
static void test_pause(void) {
  shell_t s;
  shell_input_t right = {{1, 0}, false};
  play(&s), shell_pause(&s), shell_update(&s, right, 1.0f);
  assert(at(&s, SHELL_PAUSE) && s.game.player.x == 100.0f);
  shell_resume(&s), shell_update(&s, right, DT);
  assert(at(&s, SHELL_PLAY) && s.game.player.x > 100.0f);
}

/**
 * @brief Options opened from a pause lead back to the same paused run
 *
 * @param none
 * @return none
 */
static void test_back(void) {
  shell_t s;
  play(&s), s.game.score = 300;
  shell_pause(&s), shell_options(&s);
  assert(at(&s, SHELL_OPTIONS));
  shell_back(&s), shell_resume(&s);
  assert(at(&s, SHELL_PLAY) && s.game.score == 300);
}

/**
 * @brief Playing blocks options, scores and the title
 *
 * @param none
 * @return none
 */
static void test_play_guard(void) {
  shell_t s;
  play(&s);
  shell_options(&s), shell_highscore(&s), shell_title(&s), shell_back(&s);
  assert(at(&s, SHELL_PLAY));
  shell_init(&s), shell_pause(&s), shell_resume(&s), shell_finish(&s);
  assert(at(&s, SHELL_TITLE));
}

/**
 * @brief Running out of lives ends the run and records its score once
 *
 * @param none
 * @return none
 */
static void test_finish(void) {
  shell_t s;
  play(&s), s.game.score = 300;
  s.game.life = (life_t){1, false}, s.game.health.hp = 0.0f;
  shell_update(&s, (shell_input_t){0}, DT), shell_finish(&s);
  assert(at(&s, SHELL_GAMEOVER) && highscore_count(&s.scores) == 1);
  assert(highscore_score(&s.scores, 0) == 300);
}

/**
 * @brief A run without points leaves the table empty
 *
 * @param none
 * @return none
 */
static void test_no_score(void) {
  shell_t s;
  play(&s), shell_finish(&s);
  assert(at(&s, SHELL_GAMEOVER) && highscore_count(&s.scores) == 0);
  shell_title(&s);
  assert(at(&s, SHELL_TITLE));
}

/**
 * @brief Every phase has a name and other values do not
 *
 * @param none
 * @return none
 */
static void test_name(void) {
  assert(strcmp(shell_phase_name(SHELL_TITLE), "title") == 0);
  assert(strcmp(shell_phase_name(SHELL_HIGHSCORE), "highscore") == 0);
  assert(strcmp(shell_phase_name(SHELL_COUNT), "unknown") == 0);
}

int main(void) {
  test_start(), test_start_guard(), test_difficulty(), test_pause();
  test_back(), test_play_guard(), test_finish(), test_no_score();
  test_name();
  return 0;
}
