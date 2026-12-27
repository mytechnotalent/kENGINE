/**
 * @file props.c
 * @brief Reading object properties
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

#include "props.h"
#include "json.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Largest number accepted from the file, far inside the range of an int.
#define NUM_LIMIT 1.0e9

/**
 * @brief Read a number, refusing infinite, not-a-number and huge values
 *
 * @param v node, or NULL
 * @param fallback value when absent or refused
 * @return number
 */
static double number_of(const json_node_t *v, double fallback) {
  double n = json_number(v, fallback);
  return n >= -NUM_LIMIT && n <= NUM_LIMIT ? n : fallback;
}

/**
 * @brief Whether an object's name equals a string
 *
 * @param j document
 * @param obj object node
 * @param want expected name
 * @return true on a match
 */
static bool name_is(const json_t *j, const json_node_t *obj, const char *want) {
  char buf[PROPS_TYPE];
  return json_string(json_get(j, obj, "name"), buf, sizeof(buf)) != NULL &&
         strcmp(buf, want) == 0;
}

/**
 * @brief First child of an array with a given name
 *
 * @param j document
 * @param arr array node, or NULL
 * @param name wanted name
 * @return child, or NULL
 */
static const json_node_t *named(const json_t *j, const json_node_t *arr,
                                const char *name) {
  for (int i = 0; i < json_child_count(j, arr); ++i)
    if (name_is(j, json_at(j, arr, i), name))
      return json_at(j, arr, i);
  return NULL;
}

/**
 * @brief Read a numeric custom property
 *
 * @param j document
 * @param obj object with a properties array
 * @param key property name
 * @param fallback value when absent
 * @return number
 */
static double prop_num(const json_t *j, const json_node_t *obj, const char *key,
                       double fallback) {
  const json_node_t *p = named(j, json_get(j, obj, "properties"), key);
  return number_of(json_get(j, p, "value"), fallback);
}

/**
 * @brief Copy a string member when it is present and not empty
 *
 * @param v node, or NULL
 * @param buf destination
 * @param cap capacity
 * @return true when copied
 */
static bool read_text(const json_node_t *v, char *buf, int cap) {
  return json_string(v, buf, cap) != NULL && buf[0] != '\0';
}

/**
 * @brief Copy an object's type, or its name when the type is empty
 *
 * @param j document
 * @param o object
 * @param buf destination
 * @param cap capacity
 * @return true when one was found
 */
static bool read_type(const json_t *j, const json_node_t *o, char *buf,
                      int cap) {
  return read_text(json_get(j, o, "type"), buf, cap) ||
         read_text(json_get(j, o, "name"), buf, cap);
}

/**
 * @brief Fill the cell and the property values of a record
 *
 * @param p record
 * @param j document
 * @param o object
 * @param tile tile size in pixels, above 0
 * @return none
 */
static void fill_props(props_t *p, const json_t *j, const json_node_t *o,
                       double tile) {
  p->x = (int)floor(number_of(json_get(j, o, "x"), 0) / tile);
  p->y = (int)floor(number_of(json_get(j, o, "y"), 0) / tile);
  p->hp = (int)prop_num(j, o, "hp", 1);
  p->speed = (float)prop_num(j, o, "speed", 0);
}

/**
 * @brief Read one object into the next slot, skipping the player start
 *
 * @param out list with a free slot
 * @param j document
 * @param o object
 * @param tile tile size in pixels, above 0
 * @return none
 */
static void read_thing(props_list_t *out, const json_t *j, const json_node_t *o,
                       double tile) {
  props_t *p = &out->items[out->count];
  bool named_type = read_type(j, o, p->type, sizeof(p->type));
  if (named_type && strcmp(p->type, "player_start") != 0)
    fill_props(p, j, o, tile), ++out->count;
}

/**
 * @brief Read objects until the array or the list ends
 *
 * @param out list
 * @param j document
 * @param objs objects array, or NULL
 * @param tile tile size in pixels, above 0
 * @return none
 */
static void read_all(props_list_t *out, const json_t *j,
                     const json_node_t *objs, double tile) {
  for (int i = 0; i < json_child_count(j, objs) && out->count < PROPS_MAX; ++i)
    read_thing(out, j, json_at(j, objs, i), tile);
}

// Document of the map being read.
static json_t doc;

/**
 * @brief Things array of the parsed map
 *
 * @param none
 * @return objects array, or NULL
 */
static const json_node_t *things_of(void) {
  const json_node_t *layers = json_get(&doc, json_root(&doc), "layers");
  return json_get(&doc, named(&doc, layers, "things"), "objects");
}

bool props_load(props_list_t *out, const char *json) {
  out->count = 0;
  bool parsed = json_parse(&doc, json);
  double tile = number_of(json_get(&doc, json_root(&doc), "tilewidth"), 0);
  if (parsed && tile >= 1)
    read_all(out, &doc, things_of(), tile);
  return parsed && tile >= 1;
}
