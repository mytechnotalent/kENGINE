/**
 * @file cave_test.c
 * @brief Tests Lantern Cave without a window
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

#include "dig.h"
#include "guide.h"
#include "run.h"
#include "scene.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Runs that are dug and played by the test.
#define SEEDS 10
// Levels of every run.
#define DEPTHS 6
// File for the best score of the test.
#define BEST "build/best.dat"

// A cave of one corridor, 10 cells long: columns 1 to 10 of row 1.
static cave_t hall;
// The run.
static run_t run;

/**
 * @brief Make the corridor with the player at the left and the way out
 * at the right
 *
 * @param lamp column of a lamp
 * @param shade column of a shade, 0 for none
 * @return none
 */
static void corridor(int lamp, int shade) {
  hall = (cave_t){.player = {1, 1}, .out = {10, 1}, .oil = 20};
  for (int i = 0; i < CAVE_CELLS; ++i)
    hall.rock[i / CAVE_COLS][i % CAVE_COLS] = '#';
  memset(&hall.rock[1][1], '.', 10);
  hall.lamps[0].at = (cell_t){lamp, 1}, hall.lamp_count = 1;
  hall.shades[0] = (cell_t){shade, 1}, hall.shade_count = shade > 0;
}

/**
 * @brief Walk to the right
 *
 * @param steps number of steps
 * @return none
 */
static void walk(int steps) {
  for (int i = 0; i < steps; ++i)
    cave_step(&hall, 1, 0);
}

/**
 * @brief Rock costs nothing, a step costs one oil
 *
 * @param none
 * @return none
 */
static void test_oil(void) {
  corridor(3, 0);
  assert(!cave_step(&hall, 0, 1) && !cave_step(&hall, 1, 1));
  assert(hall.oil == 20 && hall.turn == 0);
  walk(1), assert(hall.oil == 19 && cave_left(&hall) == 1);
}

/**
 * @brief A lamp gives 30 oil, once, and nobody carries more than 99
 *
 * @param none
 * @return none
 */
static void test_lamp(void) {
  corridor(3, 0), walk(2);
  assert(hall.oil == 18 + OIL_LAMP && cave_left(&hall) == 0);
  assert(cave_step(&hall, -1, 0) && cave_step(&hall, 1, 0));
  assert(hall.oil == 16 + OIL_LAMP);
  corridor(3, 0), hall.oil = 90, walk(2), assert(hall.oil == OIL_MAX);
}

/**
 * @brief The way out opens after the last lamp only, and then all is over
 *
 * @param none
 * @return none
 */
static void test_out(void) {
  corridor(3, 0), walk(9);
  assert(hall.end == CAVE_WON && !cave_step(&hall, -1, 0));
  corridor(2, 0), hall.lamps[0].at.x = 12, walk(9);
  assert(hall.end == CAVE_PLAYING && hall.player.x == 10);
}

/**
 * @brief Without a lamp it is dark after 20 turns
 *
 * @param none
 * @return none
 */
static void test_dark(void) {
  corridor(9, 0);
  for (int i = 0; i < 19; ++i)
    cave_step(&hall, 0, 0);
  assert(hall.end == CAVE_PLAYING && hall.oil == 1);
  assert(cave_step(&hall, 0, 0) && hall.end == CAVE_DARK);
}

/**
 * @brief A shade walks two turns, rests in the third, and catches the player
 *
 * @param none
 * @return none
 */
static void test_shade(void) {
  const int columns[] = {5, 4, 4, 3, 2, 2, 1};
  corridor(9, 6);
  for (int i = 0; i < 7; ++i)
    assert(hall.end == CAVE_PLAYING && cave_step(&hall, 0, 0) &&
           hall.shades[0].x == columns[i]);
  assert(hall.end == CAVE_CAUGHT);
}

/**
 * @brief A shade cannot come into the light
 *
 * @param none
 * @return none
 */
static void test_light(void) {
  corridor(2, 6), walk(1);
  for (int i = 0; i < 9; ++i)
    cave_step(&hall, 0, 0);
  assert(hall.end == CAVE_PLAYING && hall.shades[0].x > 3);
  assert(cave_light(&hall, (cell_t){3, 1}));
  assert(!cave_light(&hall, (cell_t){4, 1}));
}

/**
 * @brief Walking into a shade is the end
 *
 * @param none
 * @return none
 */
static void test_bump(void) {
  corridor(9, 2), walk(1);
  assert(hall.end == CAVE_CAUGHT && !cave_step(&hall, -1, 0));
}

/**
 * @brief Check one cave that was dug
 *
 * @param seed run
 * @param depth level
 * @return turns the guide needed
 */
static int check_cave(unsigned seed, int depth) {
  static cave_t a, b;
  int turns, tries = dig_cave(&a, seed, depth);
  assert(dig_cave(&b, seed, depth) == tries && tries < 100);
  assert(memcmp(&a, &b, sizeof(a)) == 0 && guide_wins(&a, &turns));
  assert(a.lamp_count == (depth < LAMPS_MAX ? depth + 1 : LAMPS_MAX));
  return turns;
}

/**
 * @brief Every cave can be won, and equal numbers give equal caves
 *
 * @param none
 * @return none
 */
static void test_dig(void) {
  int sum = 0;
  for (int i = 0; i < SEEDS * DEPTHS; ++i)
    sum += check_cave((unsigned)(i / DEPTHS), 1 + i % DEPTHS);
  printf("cave: %d caves can be won, in %d turns each\n", SEEDS * DEPTHS,
         sum / (SEEDS * DEPTHS));
}

/**
 * @brief Let the guide play the cave of the run to its end
 *
 * @param none
 * @return none
 */
static void play_cave(void) {
  for (cell_t s; run.cave.end == CAVE_PLAYING;) {
    s = guide_step(&run.cave);
    assert(run_turn(&run, s.x, s.y));
  }
}

/**
 * @brief Points: 10 for each lamp, 1 for each oil left
 *
 * @param none
 * @return none
 */
static void test_points(void) {
  run.best = 5, run_start(&run, 3), play_cave();
  int first = 2 * RUN_LAMP + run.cave.oil;
  assert(run.score == first && run.best == first && run.depth == 1);
  assert(!run_turn(&run, 0, 0) && run.score == first);
}

/**
 * @brief After a win one level deeper, after a loss from the beginning
 *
 * @param none
 * @return none
 */
static void test_next(void) {
  int first = run.score;
  run_next(&run, 9), assert(run.depth == 2 && run.score == first);
  run_next(&run, 9), assert(run.depth == 2);
  run.cave.end = CAVE_DARK, run_next(&run, 9);
  assert(run.depth == 1 && run.score == 0 && run.seed == 9);
  assert(run.best == first);
}

/**
 * @brief The best score comes back
 *
 * @param none
 * @return none
 */
static void test_best(void) {
  run.best = 1234, assert(run_save(&run, BEST) && !run_save(&run, ""));
  run.best = 0, assert(run_load(&run, BEST) && run.best == 1234);
  assert(!run_load(&run, "build/none.dat") && !run_load(&run, ""));
}

/**
 * @brief One changed bit in the file counts as no score
 *
 * @param none
 * @return none
 */
static void test_damage(void) {
  int size;
  unsigned char *data = LoadFileData(BEST, &size);
  data[4] ^= 1, SaveFileData(BEST, data, size), UnloadFileData(data);
  run.best = 7, assert(!run_load(&run, BEST) && run.best == 0);
}

/**
 * @brief The whole cave fits into windows of any shape
 *
 * @param none
 * @return none
 */
static void test_fits(void) {
  const int sizes[][2] = {{1100, 780}, {640, 480}, {400, 900}, {1920, 300}};
  for (int i = 0; i < 4; ++i) {
    int cell = scene_cell(sizes[i][0], sizes[i][1]);
    assert(cell > 0 && cell * CAVE_COLS <= sizes[i][0]);
    assert(cell * (CAVE_ROWS + 3) <= sizes[i][1]);
  }
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_oil(), test_lamp(), test_out(), test_dark(), test_shade();
  test_light(), test_bump(), test_dig(), test_points(), test_next();
  test_best(), test_damage(), test_fits();
  printf("cave: every test passed\n");
  return 0;
}
