/**
 * @file engine_test.c
 * @brief Uses the library as a stranger would, without any file of the game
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

#include "kengine.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// A map of the pack that comes with the game. Any Tiled map would do.
#define MAP "assets/packs/annex/store.json"

// Level of the test and its triangles.
static level_t level;
static shape_t shape;

/**
 * @brief A map becomes a level with walls, floors and a way through it
 *
 * @param none
 * @return none
 */
static void test_level(void) {
  Vector2 start = {1.5f, 1.5f}, east = {1.0f, 0.0f};
  assert(level_load(&level, MAP) && level.map.width == 20);
  assert(level_floor(&level, start, 0.3f) == 0.0f);
  Vector2 p = level_slide(&level, start, east, 0.0f, 0.3f, 1.7f);
  assert(p.x == 2.5f && !level_fits(&level, (Vector2){0, 0}, 0, 0.3f, 1.7f));
}

/**
 * @brief Triangles of the level at its current heights
 *
 * @param none
 * @return number of corners
 */
static int corners(void) {
  assert(shape_build(&shape, &level));
  return shape.count;
}

/**
 * @brief A door opens, and the triangles follow it
 *
 * @param none
 * @return none
 */
static void test_door(void) {
  const bool busy[DEF_MAX] = {false};
  int closed = corners(), tag = 1;
  assert(closed > 0 && mover_start(&level, tag, false));
  for (int i = 0; i < 60; ++i)
    mover_tick(&level, busy, 1.0f / 60.0f);
  assert(corners() != closed), shape_free(&shape);
}

/**
 * @brief A way around a wall is found
 *
 * @param none
 * @return none
 */
static void test_path(void) {
  static field_t f;
  const char *const rows[] = {"...", ".#.", ".#."};
  cell_t way[9];
  path_field(&f, &(grid_t){3, 3, rows}, (cell_t){0, 2});
  assert(path_route(&f, (cell_t){2, 2}, way, 9) == 7);
}

/**
 * @brief A number survives the way into bytes and back
 *
 * @param none
 * @return none
 */
static void test_codec(void) {
  uint8_t bytes[4];
  uint32_t in = 0xCAFE1234u, back = 0;
  codec_t w = {bytes, 4, 0, true, true}, r = {bytes, 4, 0, false, true};
  codec_u32(&w, &in), codec_u32(&r, &back);
  assert(w.ok && r.ok && back == in && bytes[0] == 0x34);
}

/**
 * @brief Pretended environment with one home folder
 *
 * @param name name of a variable
 * @return value, NULL when it is not set
 */
static const char *fake_env(const char *name) {
  return strcmp(name, "HOME") == 0 ? "/home/ana" : NULL;
}

/**
 * @brief Another program gets a user folder of its own
 *
 * @param none
 * @return none
 */
static void test_paths(void) {
  char out[PATHS_MAX];
  paths_app("Other Game", NULL);
  assert(paths_user_folder(OS_LINUX, fake_env, out, sizeof(out)));
  assert(strcmp(out, "/home/ana/.local/share/Other Game") == 0);
  assert(paths_begin(OS_LINUX, fake_env, "/nowhere/"));
}

/**
 * @brief Chance, clock, health and menu work without any setup
 *
 * @param none
 * @return none
 */
static void test_small(void) {
  rng_t a, b;
  ticker_t t;
  rng_seed(&a, 7), rng_seed(&b, 7), ticker_init(&t, 1.0f / 60.0f);
  assert(rng_next(&a) == rng_next(&b) && ticker_update(&t, 0.051f, 5) == 3);
  assert(menu_move(2, 3, 1) == 0 && safepath_name("a/b") &&
         !safepath_name("/"));
}

int main(void) {
  SetTraceLogLevel(LOG_NONE);
  test_level(), test_door(), test_path(), test_codec(), test_paths();
  test_small();
  printf("engine: library %d works alone\n", KENGINE_LIBRARY);
  return 0;
}
