/**
 * @file pipeline_doc.c
 * @brief A content pipeline that reports every step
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

#include "pipeline_doc.h"
#include "bundle.h"
#include "content_load.h"
#include "enemy_def.h"
#include "level_def.h"
#include "pack_io.h"
#include "weapon_def.h"

/**
 * @brief Count the rows of every kind
 *
 * @param rep report
 * @param t table
 * @return none
 */
static void count_kinds(pipeline_report_t *rep, const content_table_t *t) {
  rep->items = content_count_kind(t, CONTENT_ITEM);
  rep->enemies = content_count_kind(t, CONTENT_ENEMY);
  rep->weapons = content_count_kind(t, CONTENT_WEAPON);
  rep->levels = content_count_kind(t, CONTENT_LEVEL);
}

pipeline_report_t pipeline_report(const content_table_t *t,
                                  const validate_result_t *r) {
  pipeline_report_t rep = {0};
  rep.loaded = t->count;
  rep.valid = r->ok ? 1 : 0;
  count_kinds(&rep, t);
  return rep;
}

/**
 * @brief Build every typed definition
 *
 * @param t valid table
 * @return number of definitions built
 */
static int convert(const content_table_t *t) {
  weapon_def_t weapons[CONTENT_MAX];
  enemy_def_t enemies[CONTENT_MAX];
  level_def_t levels[CONTENT_MAX];
  int n = weapon_defs_from(t, weapons, CONTENT_MAX);
  n += enemy_defs_from(t, enemies, CONTENT_MAX);
  return n + level_defs_from(t, levels, CONTENT_MAX);
}

/**
 * @brief Pack the text and turn the package into bytes
 *
 * @param text content text
 * @return size in bytes, or 0 on failure
 */
static size_t bundle_size(const char *text) {
  static uint8_t bytes[PACK_FILE_MAX];
  static pack_t p;
  pack_init(&p);
  bool ok = bundle_add_text(&p, "content.txt", text);
  return ok ? pack_write(&p, bytes, sizeof(bytes)) : 0;
}

/**
 * @brief Run convert and bundle
 *
 * @param rep report of a valid table
 * @param t table
 * @param text content text
 * @return none
 */
static void run_rest(pipeline_report_t *rep, const content_table_t *t,
                     const char *text) {
  int typed = rep->weapons + rep->enemies + rep->levels;
  rep->converted = convert(t);
  rep->done[2] = rep->converted == typed;
  rep->bytes = rep->done[2] ? bundle_size(text) : 0;
  rep->done[3] = rep->bytes > 0;
}

/**
 * @brief Mark load and validate, then run the rest when both passed
 *
 * @param rep report with its counts
 * @param t table
 * @param text content text
 * @param load what the loader reported
 * @return none
 */
static void run_steps(pipeline_report_t *rep, const content_table_t *t,
                      const char *text, load_report_t load) {
  rep->done[0] = load.rows > 0 && load.bad == 0;
  rep->done[1] = rep->done[0] && rep->valid;
  if (rep->done[1])
    run_rest(rep, t, text);
}

pipeline_report_t pipeline_run(content_table_t *t, const char *text) {
  content_init(t);
  load_report_t load = content_load_report(t, text);
  validate_result_t v = content_validate(t);
  pipeline_report_t rep = pipeline_report(t, &v);
  run_steps(&rep, t, text, load);
  return rep;
}

const char *pipeline_step_name(int index) {
  const char *steps[PIPELINE_STEPS] = {"load", "validate", "convert", "bundle"};
  if (index < 0 || index >= PIPELINE_STEPS)
    return "unknown";
  return steps[index];
}

int pipeline_step_count(void) { return PIPELINE_STEPS; }
