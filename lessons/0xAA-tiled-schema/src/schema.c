/**
 * @file schema.c
 * @brief The rules a kENGINE Tiled map must follow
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

#include "schema.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief One layer name the format knows
 */
typedef struct {
  const char *name;    // Layer name.
  bool tiles;          // Tile layer or object layer.
  const char *missing; // Message when absent, NULL when optional.
} layer_rule_t;

// Every layer a map may contain.
static const layer_rule_t rules[] = {
    {"sectors", true, "missing sectors layer"},
    {"walls", true, NULL},
    {"floors", true, NULL},
    {"ceilings", true, NULL},
    {"sector_defs", false, "missing sector_defs layer"},
    {"things", false, "missing things layer"},
    {"linedefs", false, NULL},
};
// Number of layer rules.
#define RULES ((int)(sizeof(rules) / sizeof(rules[0])))

void schema_init(schema_map_t *m) { memset(m, 0, sizeof(*m)); }

bool schema_add_layer(schema_map_t *m, const char *name, bool tiles) {
  bool room = m->layer_count < SCHEMA_MAX_LAYERS;
  if (!room || name == NULL || strlen(name) >= SCHEMA_NAME)
    return false;
  schema_layer_t *l = &m->layers[m->layer_count++];
  l->tiles = tiles;
  return snprintf(l->name, SCHEMA_NAME, "%s", name) > 0;
}

bool schema_has_layer(const schema_map_t *m, const char *name) {
  for (int i = 0; name != NULL && i < m->layer_count; ++i)
    if (strcmp(m->layers[i].name, name) == 0)
      return true;
  return false;
}

/**
 * @brief Rule for a layer name
 *
 * @param name layer name
 * @return rule, or NULL when the name is unknown
 */
static const layer_rule_t *find_rule(const char *name) {
  for (int i = 0; i < RULES; ++i)
    if (strcmp(rules[i].name, name) == 0)
      return &rules[i];
  return NULL;
}

/**
 * @brief First problem with the size of the map
 *
 * @param m map
 * @return message, or NULL
 */
static const char *size_problem(const schema_map_t *m) {
  if (m->tile_w <= 0 || m->tile_w != m->tile_h)
    return "tiles must be square";
  return m->width > 0 && m->height > 0 ? NULL : "map size must be positive";
}

/**
 * @brief First problem with the map as a whole
 *
 * @param m map
 * @return message, or NULL
 */
static const char *map_problem(const schema_map_t *m) {
  if (m->version != SCHEMA_VERSION)
    return "schema_version must be 1";
  if (!m->orthogonal || m->infinite)
    return "map must be orthogonal and finite";
  return size_problem(m);
}

/**
 * @brief First layer with an unknown name or the wrong kind
 *
 * @param m map
 * @return message, or NULL
 */
static const char *layer_problem(const schema_map_t *m) {
  for (int i = 0; i < m->layer_count; ++i) {
    const layer_rule_t *r = find_rule(m->layers[i].name);
    if (r == NULL || r->tiles != m->layers[i].tiles)
      return r == NULL ? "unknown layer name" : "layer has the wrong kind";
  }
  return NULL;
}

/**
 * @brief First required layer that is absent
 *
 * @param m map
 * @return message, or NULL
 */
static const char *missing_layer(const schema_map_t *m) {
  for (int i = 0; i < RULES; ++i)
    if (rules[i].missing != NULL && !schema_has_layer(m, rules[i].name))
      return rules[i].missing;
  return NULL;
}

const char *schema_error(const schema_map_t *m) {
  const char *err = map_problem(m);
  err = err != NULL ? err : layer_problem(m);
  err = err != NULL ? err : missing_layer(m);
  if (err == NULL && m->bad_tag != 0)
    err = "linedef tag has no sector";
  return err != NULL ? err : "ok";
}

bool schema_valid(const schema_map_t *m) {
  return strcmp(schema_error(m), "ok") == 0;
}
