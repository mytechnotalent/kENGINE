/**
 * @file level_map.c
 * @brief Match a level row with its map file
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

#include "level_map.h"
#include "schema_read.h"
#include <stdio.h>

// Room for assets/maps/, the longest name and .json.
#define PATH_MAX_LEN 64

bool level_map_path(const level_def_t *d, char *buf, int cap) {
  int n = snprintf(buf, (size_t)cap, "assets/maps/%s.json", d->name);
  return n > 0 && n < cap;
}

/**
 * @brief Read the map of a level
 *
 * @param d level
 * @param m receives the map description
 * @return true when the file was read and is JSON
 */
static bool read_map(const level_def_t *d, schema_map_t *m) {
  char path[PATH_MAX_LEN];
  schema_init(m);
  return level_map_path(d, path, sizeof(path)) && schema_read_file(m, path);
}

const char *level_map_check(const level_def_t *d, schema_map_t *m) {
  if (!read_map(d, m))
    return "map file missing or not JSON";
  if (!schema_valid(m))
    return schema_error(m);
  return m->sector_count == d->rooms ? "ok" : "room count differs from the map";
}
