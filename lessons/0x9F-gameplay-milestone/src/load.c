/**
 * @file load.c
 * @brief Load a run: missing, damaged and out-of-range files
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

#include "load.h"
#include <stdio.h>

void load_defaults(save_t *out) { *out = (save_t){0, 1, 3}; }

/**
 * @brief Whether a value lies in a range
 *
 * @param v value
 * @param lo lowest
 * @param hi highest
 * @return true when inside
 */
static bool within(int v, int lo, int hi) { return v >= lo && v <= hi; }

/**
 * @brief Whether a run with these values can be played
 *
 * @param s save data
 * @return true when every field makes sense
 */
static bool valid(const save_t *s) {
  return s->score >= 0 && within(s->level, 1, LOAD_LEVEL_MAX) &&
         within(s->lives, 1, LOAD_LIVES_MAX);
}

/**
 * @brief Whether a file can be opened
 *
 * @param path file path
 * @return true when it exists
 */
static bool exists(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  fclose(f);
  return true;
}

load_status_t load_game(save_t *out, const char *path) {
  save_t tmp;
  if (!exists(path))
    return LOAD_MISSING;
  if (!save_read(path, &tmp) || !valid(&tmp))
    return LOAD_BAD;
  return *out = tmp, LOAD_OK;
}

const char *load_status_name(load_status_t s) {
  if (s == LOAD_OK)
    return "loaded";
  if (s == LOAD_MISSING)
    return "no save file";
  return "save file is damaged";
}
