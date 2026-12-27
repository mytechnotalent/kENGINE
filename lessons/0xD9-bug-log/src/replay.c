/**
 * @file replay.c
 * @brief Recorded games as text files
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

#include "replay.h"
#include "campaign.h"
#include "textfile.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Largest file in bytes.
#define TEXT_MAX (512 * 1024)
// Most lines: every run, and room for comments.
#define LINES_MAX (RUNS_MAX + 64)
// Columns of one line after the word run.
#define COLUMNS 8

// File content and its lines.
static char text[TEXT_MAX];
static char *lines[LINES_MAX];

void replay_new(replay_t *r, int level, int skill, unsigned seed) {
  r->level = level, r->skill = skill, r->seed = seed, r->count = 0;
}

/**
 * @brief Whether two commands ask for the same
 *
 * @param a command
 * @param b command
 * @return true when every field agrees
 */
static bool equal(const cmd_t *a, const cmd_t *b) {
  return a->forward == b->forward && a->strafe == b->strafe &&
         a->turn == b->turn && a->tilt == b->tilt && a->fire == b->fire &&
         a->use == b->use && a->weapon == b->weapon;
}

bool replay_add(replay_t *r, const cmd_t *c) {
  if (r->count > 0 && equal(&r->runs[r->count - 1].command, c))
    return ++r->runs[r->count - 1].steps, true;
  if (r->count >= RUNS_MAX)
    return false;
  r->runs[r->count++] = (run_t){1, *c};
  return true;
}

/**
 * @brief Write one run
 *
 * Nine digits are enough to bring back every float exactly.
 *
 * @param f file
 * @param r run
 * @return none
 */
static void write_run(FILE *f, const run_t *r) {
  const cmd_t *c = &r->command;
  fprintf(f, "run %d %.9g %.9g %.9g %.9g %d %d %d\n", r->steps, c->forward,
          c->strafe, c->turn, c->tilt, c->fire, c->use, c->weapon);
}

/**
 * @brief Write the game and every run
 *
 * @param f file
 * @param r recording
 * @return none
 */
static void write_all(FILE *f, const replay_t *r) {
  fprintf(f, "level %d skill %d seed %u\n", r->level + 1, r->skill, r->seed);
  for (int i = 0; i < r->count; ++i)
    write_run(f, &r->runs[i]);
}

bool replay_save(const replay_t *r, const char *path) {
  FILE *f = fopen(path, "w");
  if (f == NULL)
    return false;
  write_all(f, r);
  return fclose(f) == 0;
}

/**
 * @brief Add a run when it makes sense
 *
 * @param r recording
 * @param run run
 * @return false for no steps, for infinite numbers and for a full recording
 */
static bool push(replay_t *r, run_t run) {
  const cmd_t *c = &run.command;
  if (run.steps < 1 || r->count >= RUNS_MAX ||
      !isfinite(c->forward + c->strafe + c->turn + c->tilt))
    return false;
  return r->runs[r->count++] = run, true;
}

/**
 * @brief Read one run
 *
 * @param r recording
 * @param line text after the word run
 * @return true when all eight numbers are there
 */
static bool read_run(replay_t *r, const char *line) {
  int steps, fire, use;
  cmd_t c = {0};
  int n = sscanf(line, "%d %f %f %f %f %d %d %d", &steps, &c.forward, &c.strafe,
                 &c.turn, &c.tilt, &fire, &use, &c.weapon);
  c.fire = n == COLUMNS && fire != 0, c.use = n == COLUMNS && use != 0;
  return n == COLUMNS && push(r, (run_t){steps, c});
}

/**
 * @brief Read the line that says which game was recorded
 *
 * @param r recording
 * @param line text
 * @return true when level, difficulty and seed are there
 */
static bool read_game(replay_t *r, const char *line) {
  bool ok = sscanf(line, "level %d skill %d seed %u", &r->level, &r->skill,
                   &r->seed) == 3;
  r->level -= ok ? 1 : 0;
  return ok;
}

/**
 * @brief Read one line
 *
 * @param r recording
 * @param line text without spaces at its ends
 * @return false when the line makes no sense
 */
static bool read_line(replay_t *r, const char *line) {
  if (strncmp(line, "run ", 4) == 0)
    return read_run(r, line + 4);
  return line[0] == '\0' || line[0] == '#' || read_game(r, line);
}

bool replay_load(replay_t *r, const char *path) {
  replay_new(r, -1, 1, 0);
  bool ok = file_read(path, text, TEXT_MAX) >= 0;
  int n = ok ? text_lines(text, lines, LINES_MAX) : 0;
  for (int i = 0; i < n; ++i)
    ok = ok && read_line(r, lines[i]);
  return ok && r->level >= 0;
}

bool replay_start(const replay_t *r, sim_t *s) {
  if (r->level < 0 || r->level >= CAMPAIGN_COUNT ||
      !sim_load(s, CAMPAIGN[r->level].file, r->skill))
    return false;
  rng_seed(&s->rng, r->seed);
  return true;
}

void replay_play(const replay_t *r, sim_t *s) {
  for (int i = 0; i < r->count; ++i)
    for (int n = 0; n < r->runs[i].steps; ++n)
      sim_tick(s, &r->runs[i].command);
}
