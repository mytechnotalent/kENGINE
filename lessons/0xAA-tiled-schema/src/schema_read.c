/**
 * @file schema_read.c
 * @brief Fill a schema description from a Tiled JSON file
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

#include "schema_read.h"
#include "json.h"
#include "textfile.h"
#include <stddef.h>
#include <string.h>

// Largest map file, terminator included.
#define MAP_TEXT_MAX 32768
// Largest whole number accepted from a map.
#define WHOLE_MAX 1000000

/**
 * @brief Whole number member of an object
 *
 * @param j document
 * @param obj object
 * @param key member name
 * @return number, or 0 when missing or out of range
 */
static int whole(const json_t *j, const json_node_t *obj, const char *key) {
  double v = json_number(json_get(j, obj, key), 0);
  return v > 0 && v < WHOLE_MAX ? (int)v : 0;
}

/**
 * @brief Whether a text member has one exact value
 *
 * @param j document
 * @param obj object
 * @param key member name
 * @param want expected text
 * @return true when equal
 */
static bool text_is(const json_t *j, const json_node_t *obj, const char *key,
                    const char *want) {
  char buf[SCHEMA_NAME];
  const char *got = json_string(json_get(j, obj, key), buf, sizeof(buf));
  return got != NULL && strcmp(got, want) == 0;
}

/**
 * @brief Find the element of an array whose name matches
 *
 * @param j document
 * @param list array of objects
 * @param name wanted name
 * @return element, or NULL
 */
static const json_node_t *find_named(const json_t *j, const json_node_t *list,
                                     const char *name) {
  for (int i = 0; i < json_child_count(j, list); ++i)
    if (text_is(j, json_at(j, list, i), "name", name))
      return json_at(j, list, i);
  return NULL;
}

/**
 * @brief Whole number custom property
 *
 * @param j document
 * @param obj map, layer or object
 * @param name property name
 * @return number, or 0 when missing
 */
static int prop(const json_t *j, const json_node_t *obj, const char *name) {
  return whole(j, find_named(j, json_get(j, obj, "properties"), name), "value");
}

/**
 * @brief Whether a sector definition carries a tag
 *
 * @param j document
 * @param defs sector_defs objects
 * @param tag tag of a linedef
 * @return true when one does
 */
static bool has_sector(const json_t *j, const json_node_t *defs, int tag) {
  for (int i = 0; i < json_child_count(j, defs); ++i)
    if (prop(j, json_at(j, defs, i), "tag") == tag)
      return true;
  return false;
}

/**
 * @brief Tag of one linedef when no sector has it
 *
 * @param j document
 * @param line linedef object
 * @param defs sector_defs objects
 * @return tag, or 0 when it is good
 */
static int bad_tag(const json_t *j, const json_node_t *line,
                   const json_node_t *defs) {
  int tag = prop(j, line, "tag");
  return tag == 0 || has_sector(j, defs, tag) ? 0 : tag;
}

/**
 * @brief First linedef tag that names no sector
 *
 * @param j document
 * @param lines linedefs objects
 * @param defs sector_defs objects
 * @return tag, or 0 when all are good
 */
static int find_bad_tag(const json_t *j, const json_node_t *lines,
                        const json_node_t *defs) {
  int bad = 0;
  for (int i = 0; bad == 0 && i < json_child_count(j, lines); ++i)
    bad = bad_tag(j, json_at(j, lines, i), defs);
  return bad;
}

/**
 * @brief Count the sectors and check the linedef tags
 *
 * @param m map
 * @param j document
 * @param layers layers array
 * @return none
 */
static void read_tags(schema_map_t *m, const json_t *j,
                      const json_node_t *layers) {
  const json_node_t *d = find_named(j, layers, "sector_defs");
  const json_node_t *l = find_named(j, layers, "linedefs");
  const json_node_t *defs = json_get(j, d, "objects");
  m->sector_count = json_child_count(j, defs);
  m->bad_tag = find_bad_tag(j, json_get(j, l, "objects"), defs);
}

/**
 * @brief Record the name and kind of one layer
 *
 * @param m map
 * @param j document
 * @param layer layer object
 * @return none
 */
static void read_layer(schema_map_t *m, const json_t *j,
                       const json_node_t *layer) {
  char buf[SCHEMA_NAME];
  const char *name = json_string(json_get(j, layer, "name"), buf, sizeof(buf));
  bool tiles = text_is(j, layer, "type", "tilelayer");
  schema_add_layer(m, name != NULL ? name : "?", tiles);
}

/**
 * @brief Read the map numbers
 *
 * @param m map
 * @param j document
 * @param root map object
 * @return none
 */
static void read_size(schema_map_t *m, const json_t *j,
                      const json_node_t *root) {
  m->tile_w = whole(j, root, "tilewidth");
  m->tile_h = whole(j, root, "tileheight");
  m->width = whole(j, root, "width");
  m->height = whole(j, root, "height");
}

/**
 * @brief Read the map version, shape and size
 *
 * @param m map
 * @param j document
 * @param root map object
 * @return none
 */
static void read_map(schema_map_t *m, const json_t *j,
                     const json_node_t *root) {
  const json_node_t *inf = json_get(j, root, "infinite");
  m->infinite = inf != NULL && inf->num != 0;
  m->orthogonal = text_is(j, root, "orientation", "orthogonal");
  m->version = prop(j, root, "schema_version");
  read_size(m, j, root);
}

/**
 * @brief Read everything the schema needs from a parsed document
 *
 * @param m map
 * @param j document
 * @return none
 */
static void read_document(schema_map_t *m, const json_t *j) {
  const json_node_t *root = json_root(j);
  const json_node_t *layers = json_get(j, root, "layers");
  read_map(m, j, root);
  read_tags(m, j, layers);
  for (int i = 0; i < json_child_count(j, layers); ++i)
    read_layer(m, j, json_at(j, layers, i));
}

bool schema_read(schema_map_t *m, const char *text) {
  static json_t j;
  schema_init(m);
  if (!json_parse(&j, text))
    return false;
  read_document(m, &j);
  return true;
}

bool schema_read_file(schema_map_t *m, const char *path) {
  static char text[MAP_TEXT_MAX];
  int n = file_read(path, text, sizeof(text));
  schema_init(m);
  return n >= 0 && n < MAP_TEXT_MAX - 1 && schema_read(m, text);
}
