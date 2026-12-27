/**
 * @file replay_test.c
 * @brief Tests of recorded games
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

#include "bot.h"
#include "replay.h"
#include "savegame.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Files of the test.
#define FILE_NAME "build/replay.txt"
#define SAVE_A "build/replay_a.sav"
#define SAVE_B "build/replay_b.sav"

// Recording, its copy from the file, two levels and a bot.
static replay_t a, b;
static sim_t s, t;
static bot_t bot;
// Contents of two save files.
static unsigned char first[SAVE_MAX], second[SAVE_MAX];

/**
 * @brief Equal commands become one run, other ones start a new run
 *
 * @param none
 * @return none
 */
static void test_runs(void) {
  cmd_t walk = {.forward = 1}, fire = {.fire = true};
  replay_new(&a, 0, 1, 7);
  assert(replay_add(&a, &walk) && replay_add(&a, &walk));
  assert(replay_add(&a, &fire) && a.count == 2);
  assert(a.runs[0].steps == 2 && a.runs[1].steps == 1);
}

/**
 * @brief A full recording refuses another run
 *
 * @param none
 * @return none
 */
static void test_full(void) {
  cmd_t odd = {.weapon = 1}, even = {0}, other = {.weapon = 3};
  replay_new(&a, 0, 1, 7);
  for (int i = 0; i < RUNS_MAX; ++i)
    assert(replay_add(&a, i % 2 == 0 ? &even : &odd));
  assert(replay_add(&a, &odd));
  assert(!replay_add(&a, &other) && a.count == RUNS_MAX);
}

/**
 * @brief Let the bot play the first level and record it
 *
 * @param none
 * @return none
 */
static void record(void) {
  replay_new(&a, 0, 2, 4711);
  assert(replay_start(&a, &s));
  while (s.status == SIM_PLAYING) {
    cmd_t c = bot_think(&bot, &s);
    assert(replay_add(&a, &c)), sim_tick(&s, &c);
  }
}

/**
 * @brief Read a whole file
 *
 * @param path file
 * @param to buffer of SAVE_MAX bytes
 * @return number of bytes
 */
static size_t slurp(const char *path, unsigned char *to) {
  FILE *f = fopen(path, "rb");
  assert(f != NULL);
  size_t n = fread(to, 1, SAVE_MAX, f);
  fclose(f);
  return n;
}

/**
 * @brief Whether two levels give the same save file, byte for byte
 *
 * @param none
 * @return true when s and t are equal
 */
static bool same_state(void) {
  static flow_t flow;
  assert(save_write(SAVE_A, &flow, &s) && save_write(SAVE_B, &flow, &t));
  size_t n = slurp(SAVE_A, first);
  return n == slurp(SAVE_B, second) && memcmp(first, second, n) == 0;
}

/**
 * @brief A recording from a file ends in exactly the same game
 *
 * @param none
 * @return none
 */
static void test_same_end(void) {
  record();
  assert(replay_save(&a, FILE_NAME) && replay_load(&b, FILE_NAME));
  assert(replay_start(&b, &t));
  replay_play(&b, &t);
  assert(t.status == SIM_DONE && t.tick == s.tick && same_state());
  printf("replay: %d steps in %d runs end the same\n", t.tick, b.count);
}

/**
 * @brief Another seed gives another game
 *
 * @param none
 * @return none
 */
static void test_seed(void) {
  b.seed = 1;
  assert(replay_start(&b, &t));
  replay_play(&b, &t);
  assert(t.rng.state != s.rng.state);
}

/**
 * @brief Read a recording with this text
 *
 * @param text content of the file
 * @return true when it was accepted
 */
static bool accepts(const char *text) {
  FILE *f = fopen(FILE_NAME, "w");
  assert(f != NULL && fputs(text, f) >= 0 && fclose(f) == 0);
  return replay_load(&b, FILE_NAME);
}

/**
 * @brief Comments are fine
 *
 * @param none
 * @return none
 */
static void test_text(void) {
  assert(accepts("# hi\n\nlevel 2 skill 0 seed 5\nrun 3 1 0 0 0 0 0 0\n"));
  assert(b.level == 1 && b.skill == 0 && b.seed == 5 && b.count == 1);
  assert(b.runs[0].steps == 3 && b.runs[0].command.forward == 1.0f);
  assert(accepts("level 9 skill 0 seed 5\n") && !replay_start(&b, &t));
}

/**
 * @brief Nonsense is refused
 *
 * @param none
 * @return none
 */
static void test_nonsense(void) {
  assert(accepts("level 1 skill 0 seed 5\n"));
  assert(!accepts("level 1 skill 0 seed 5\nwalk 3\n"));
  assert(!accepts("level 1 skill 0 seed 5\nrun 3 1 0\n"));
  assert(!accepts("level 1 skill 0 seed 5\nrun 0 1 0 0 0 0 0 0\n"));
  assert(!accepts("level 1 skill 0 seed 5\nrun 3 nan 0 0 0 0 0 0\n"));
  assert(!accepts("run 3 1 0 0 0 0 0 0\n") && !replay_load(&b, "build/none"));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_runs(), test_full();
  test_same_end(), test_seed();
  test_text(), test_nonsense();
  puts("replay: every test passed");
  return 0;
}
