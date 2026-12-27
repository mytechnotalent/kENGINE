/**
 * @file replay.h
 * @brief Header for recorded games
 * @author Kevin Thomas
 * @date December 26, 2026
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#ifndef REPLAY_H
#define REPLAY_H

#include "sim.h"

// Most groups of equal commands in one recording.
#define RUNS_MAX 4096

/**
 * @brief The same command held for some steps
 */
typedef struct {
  int steps;     // Number of steps.
  cmd_t command; // Command of every one of them.
} run_t;

/**
 * @brief Everything needed to play a game again
 */
typedef struct {
  int level;            // Level of the campaign, from 0.
  int skill;            // Difficulty.
  unsigned seed;        // Start of the random numbers.
  int count;            // Runs stored.
  run_t runs[RUNS_MAX]; // Commands in order.
} replay_t;

/**
 * @brief Start an empty recording
 *
 * @param r recording
 * @param level level from 0
 * @param skill difficulty
 * @param seed start of the random numbers
 * @return none
 */
void replay_new(replay_t *r, int level, int skill, unsigned seed);

/**
 * @brief Add the command of one step
 *
 * @param r recording
 * @param c command
 * @return false when the recording is full
 */
bool replay_add(replay_t *r, const cmd_t *c);

/**
 * @brief Write a recording as text
 *
 * @param r recording
 * @param path file
 * @return true on success
 */
bool replay_save(const replay_t *r, const char *path);

/**
 * @brief Read a recording
 *
 * @param r recording
 * @param path file
 * @return false when the file is missing or a line makes no sense
 */
bool replay_load(replay_t *r, const char *path);

/**
 * @brief Load the level of a recording and set its random numbers
 *
 * @param r recording
 * @param s simulation to fill
 * @return true on success
 */
bool replay_start(const replay_t *r, sim_t *s);

/**
 * @brief Give every recorded command to a level
 *
 * @param r recording
 * @param s simulation from replay_start
 * @return none
 */
void replay_play(const replay_t *r, sim_t *s);

#endif // REPLAY_H
