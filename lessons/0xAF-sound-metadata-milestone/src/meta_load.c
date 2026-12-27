/**
 * @file meta_load.c
 * @brief Read map metadata from a Tiled JSON file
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

#include "meta_load.h"
#include "json.h"
#include "textfile.h"
#include <stddef.h>
#include <string.h>

// Largest map file, terminator included.
#define MAP_TEXT_MAX 32768
// Largest whole number accepted from a map.
#define WHOLE_MAX 1000000

/**
 * @brief Whether a property has a name
 *
 * @param j document
 * @param p property object
 * @param name wanted name
 * @return true when equal
 */
static bool is_named(const json_t *j, const json_node_t *p, const char *name) {
  char key[META_TEXT];
  const char *got = json_string(json_get(j, p, "name"), key, sizeof(key));
  return got != NULL && strcmp(got, name) == 0;
}

/**
 * @brief Value of a custom map property
 *
 * @param j document
 * @param name property name
 * @return value node, or NULL when missing
 */
static const json_node_t *property(const json_t *j, const char *name) {
  const json_node_t *list = json_get(j, json_root(j), "properties");
  for (int i = 0; i < json_child_count(j, list); ++i)
    if (is_named(j, json_at(j, list, i), name))
      return json_get(j, json_at(j, list, i), "value");
  return NULL;
}

/**
 * @brief Copy a text property over a default
 *
 * @param j document
 * @param name property name
 * @param dst field of META_TEXT bytes, kept when the property is missing or too
 * long
 * @return none
 */
static void read_text(const json_t *j, const char *name, char *dst) {
  char buf[META_TEXT];
  if (json_string(property(j, name), buf, sizeof(buf)) != NULL)
    memcpy(dst, buf, strlen(buf) + 1);
}

/**
 * @brief Whole number property with a default
 *
 * @param j document
 * @param name property name
 * @param fallback value when missing
 * @return number, or -1 when it is out of range
 */
static int read_whole(const json_t *j, const char *name, int fallback) {
  double v = json_number(property(j, name), fallback);
  return v >= 0 && v < WHOLE_MAX ? (int)v : -1;
}

/**
 * @brief Copy every known property into the metadata
 *
 * @param m metadata with defaults
 * @param j parsed map
 * @return none
 */
static void read_all(map_meta_t *m, const json_t *j) {
  int version = read_whole(j, "map_version", m->version);
  int par_time = read_whole(j, "par_time", m->par_time);
  read_text(j, "title", m->name);
  read_text(j, "author", m->author);
  meta_set_info(m, version, par_time);
}

bool meta_from_map(map_meta_t *m, const char *text) {
  static json_t j;
  meta_init(m);
  if (!json_parse(&j, text))
    return false;
  read_all(m, &j);
  return true;
}

bool meta_load(map_meta_t *m, const char *path) {
  static char text[MAP_TEXT_MAX];
  int n = file_read(path, text, sizeof(text));
  meta_init(m);
  return n >= 0 && n < MAP_TEXT_MAX - 1 && meta_from_map(m, text);
}
