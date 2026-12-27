/**
 * @file shell.h
 * @brief Header for the game shell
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

#ifndef SHELL_H
#define SHELL_H

#include "gamestate.h"
#include "highscore.h"
#include "load.h"
#include "options.h"

/**
 * @brief Phases of the game
 */
typedef enum {
  SHELL_TITLE,     // Title screen.
  SHELL_PLAY,      // Gameplay.
  SHELL_PAUSE,     // Pause overlay.
  SHELL_GAMEOVER,  // The run has ended.
  SHELL_OPTIONS,   // Options screen.
  SHELL_HIGHSCORE, // High-score screen.
  SHELL_COUNT,     // Number of phases.
} shell_phase_t;

/**
 * @brief What the player wants this frame
 */
typedef struct {
  Vector2 dir; // Walking direction, -1 to 1 per axis.
  bool fire;   // Fire one shell.
} shell_input_t;

/**
 * @brief The whole game: one phase and every subsystem
 */
typedef struct {
  shell_phase_t phase; // Current phase.
  shell_phase_t back;  // Phase that opened options or scores.
  gamestate_t game;    // The run.
  options_t options;   // Settings.
  highscores_t scores; // Best runs since the program started.
} shell_t;

/**
 * @brief Start on the title with default settings and an empty table
 *
 * @param s shell
 * @return none
 */
void shell_init(shell_t *s);

/**
 * @brief Start a run at the chosen difficulty, from the title or after a run
 *
 * @param s shell
 * @return none
 */
void shell_start(shell_t *s);

/**
 * @brief Pause, from play only
 *
 * @param s shell
 * @return none
 */
void shell_pause(shell_t *s);

/**
 * @brief Resume, from pause only
 *
 * @param s shell
 * @return none
 */
void shell_resume(shell_t *s);

/**
 * @brief End the run and record its score, from play only
 *
 * @param s shell
 * @return none
 */
void shell_finish(shell_t *s);

/**
 * @brief Go to the title, from pause or after a run
 *
 * @param s shell
 * @return none
 */
void shell_title(shell_t *s);

/**
 * @brief Open the options, from the title or pause
 *
 * @param s shell
 * @return none
 */
void shell_options(shell_t *s);

/**
 * @brief Open the high scores, from the title or pause
 *
 * @param s shell
 * @return none
 */
void shell_highscore(shell_t *s);

/**
 * @brief Leave options or scores for the phase that opened them
 *
 * @param s shell
 * @return none
 */
void shell_back(shell_t *s);

/**
 * @brief Advance the run by one frame, in play only
 *
 * @param s shell
 * @param in what the player wants
 * @param dt seconds
 * @return none
 */
void shell_update(shell_t *s, shell_input_t in, float dt);

/**
 * @brief Save score, level and lives, from pause only
 *
 * @param s shell
 * @param path file path
 * @return true when the file was written
 */
bool shell_save(const shell_t *s, const char *path);

/**
 * @brief Start a run from a save, from the title only
 *
 * @param s shell
 * @param path file path
 * @return LOAD_OK when a run started
 */
load_status_t shell_continue(shell_t *s, const char *path);

/**
 * @brief Current phase
 *
 * @param s shell
 * @return phase
 */
shell_phase_t shell_phase(const shell_t *s);

/**
 * @brief Name of a phase
 *
 * @param p phase
 * @return name, or "unknown"
 */
const char *shell_phase_name(shell_phase_t p);

#endif // SHELL_H
