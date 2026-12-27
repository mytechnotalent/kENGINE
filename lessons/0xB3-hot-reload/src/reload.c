/**
 * @file reload.c
 * @brief Swap in new content only when it is good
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

#include "reload.h"
#include "content_load.h"
#include "validate.h"

void reload_init(reload_state_t *r) {
  *r = (reload_state_t){0, 0, 0, 0, 0, "nothing loaded"};
}

unsigned reload_stamp(long mod_time, long size) {
  unsigned v = (unsigned)mod_time * 31u + (unsigned)size;
  return v != 0 ? v : 1;
}

/**
 * @brief Parse and validate new text into a spare table
 *
 * @param r state, receives the error
 * @param next spare empty table
 * @param text new source text
 * @return true when every line and the whole table are good
 */
static bool check_next(reload_state_t *r, content_table_t *next,
                       const char *text) {
  load_report_t rep = content_load_report(next, text);
  validate_result_t v = content_validate(next);
  r->bad_line = rep.first_bad;
  r->error = rep.bad > 0 ? "bad line" : v.error;
  return rep.bad == 0 && v.ok;
}

/**
 * @brief Replace the table in use
 *
 * @param r state
 * @param t table to replace
 * @param next checked table
 * @param version version of the new content
 * @return none
 */
static void commit(reload_state_t *r, content_table_t *t,
                   const content_table_t *next, unsigned version) {
  *t = *next;
  r->version = version;
  r->loaded = next->count;
  r->reloads++;
}

/**
 * @brief Try one new version and swap it in when it is good
 *
 * @param r state
 * @param t table to replace
 * @param text new source text
 * @param version version of the text
 * @return true when the table was replaced
 */
static bool try_version(reload_state_t *r, content_table_t *t, const char *text,
                        unsigned version) {
  content_table_t next = {.count = 0};
  bool good = check_next(r, &next, text);
  if (good)
    commit(r, t, &next, version);
  return good;
}

bool reload_apply(reload_state_t *r, content_table_t *t, const char *text,
                  unsigned version) {
  if (version == r->seen)
    return false;
  r->seen = version;
  return try_version(r, t, text, version);
}
