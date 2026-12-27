/**
 * @file shell.c
 * @brief The shell: phases, guarded transitions and the run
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

void shell_init(shell_t *s) {
  *s = (shell_t){0};
  options_init(&s->options);
  highscore_init(&s->scores);
  gamestate_init(&s->game, DIFF_NORMAL);
}

/**
 * @brief Whether the shell is in one of two phases
 *
 * @param s shell
 * @param a first phase
 * @param b second phase
 * @return true when in either
 */
static bool in_either(const shell_t *s, shell_phase_t a, shell_phase_t b) {
  return s->phase == a || s->phase == b;
}

void shell_start(shell_t *s) {
  if (!in_either(s, SHELL_TITLE, SHELL_GAMEOVER))
    return;
  gamestate_init(&s->game, (diff_t)options_difficulty(&s->options));
  s->phase = SHELL_PLAY;
}

void shell_pause(shell_t *s) {
  if (s->phase != SHELL_PLAY)
    return;
  gamestate_pause(&s->game);
  s->phase = SHELL_PAUSE;
}

void shell_resume(shell_t *s) {
  if (s->phase != SHELL_PAUSE)
    return;
  gamestate_resume(&s->game);
  s->phase = SHELL_PLAY;
}

void shell_finish(shell_t *s) {
  if (s->phase != SHELL_PLAY)
    return;
  if (s->game.score > 0)
    highscore_add(&s->scores, "YOU", s->game.score);
  s->phase = SHELL_GAMEOVER;
}

void shell_title(shell_t *s) {
  if (in_either(s, SHELL_PAUSE, SHELL_GAMEOVER))
    s->phase = SHELL_TITLE;
}

/**
 * @brief Open a screen and remember where it was opened
 *
 * @param s shell
 * @param p phase to open
 * @return none
 */
static void open_screen(shell_t *s, shell_phase_t p) {
  if (!in_either(s, SHELL_TITLE, SHELL_PAUSE))
    return;
  s->back = s->phase;
  s->phase = p;
}

void shell_options(shell_t *s) { open_screen(s, SHELL_OPTIONS); }

void shell_highscore(shell_t *s) { open_screen(s, SHELL_HIGHSCORE); }

void shell_back(shell_t *s) {
  if (in_either(s, SHELL_OPTIONS, SHELL_HIGHSCORE))
    s->phase = s->back;
}

/**
 * @brief Move, fire, advance and check for the end
 *
 * @param s shell
 * @param in what the player wants
 * @param dt seconds
 * @return none
 */
static void step_run(shell_t *s, shell_input_t in, float dt) {
  gamestate_move(&s->game, in.dir, dt);
  if (in.fire)
    gamestate_fire(&s->game);
  gamestate_update(&s->game, dt);
  if (gamestate_over(&s->game))
    shell_finish(s);
}

void shell_update(shell_t *s, shell_input_t in, float dt) {
  if (s->phase == SHELL_PLAY)
    step_run(s, in, dt);
}

bool shell_save(const shell_t *s, const char *path) {
  if (s->phase != SHELL_PAUSE)
    return false;
  save_t d = {s->game.score, 1, life_count(&s->game.life)};
  return save_write(path, &d);
}

/**
 * @brief Start a run and put the saved values into it
 *
 * @param s shell
 * @param d saved values
 * @return none
 */
static void start_from(shell_t *s, const save_t *d) {
  shell_start(s);
  s->game.score = d->score;
  life_init(&s->game.life, d->lives);
}

load_status_t shell_continue(shell_t *s, const char *path) {
  save_t d;
  load_defaults(&d);
  load_status_t status = load_game(&d, path);
  if (s->phase == SHELL_TITLE && status == LOAD_OK)
    start_from(s, &d);
  return status;
}

shell_phase_t shell_phase(const shell_t *s) { return s->phase; }

const char *shell_phase_name(shell_phase_t p) {
  static const char *names[] = {"title",    "play",    "pause",
                                "gameover", "options", "highscore"};
  if ((int)p < 0 || p >= SHELL_COUNT)
    return "unknown";
  return names[p];
}
