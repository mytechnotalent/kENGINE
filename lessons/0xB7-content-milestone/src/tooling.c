/**
 * @file tooling.c
 * @brief The whole content pipeline behind one owner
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

#include "tooling.h"
#include "bundle.h"
#include "content_load.h"
#include "pack_io.h"

// Entry name of the content text.
#define CONTENT_ENTRY "content.txt"

void tooling_init(tooling_t *t) {
  pack_init(&t->bundle);
  content_init(&t->table);
  t->result = content_validate(&t->table);
  reload_init(&t->reload);
}

/**
 * @brief Pack the text, turn the package into bytes and read it back
 *
 * @param out receives the package
 * @param text content text
 * @return true when the bytes were a good package
 */
static bool round_trip(pack_t *out, const char *text) {
  static uint8_t bytes[PACK_FILE_MAX];
  pack_init(out);
  if (!bundle_add_text(out, CONTENT_ENTRY, text))
    return false;
  size_t n = pack_write(out, bytes, sizeof(bytes));
  return n > 0 && pack_read(out, bytes, n);
}

/**
 * @brief Unpack the text and load the table from it
 *
 * @param t state
 * @param p package read back from bytes
 * @param version version of the text
 * @return true when the table was replaced
 */
static bool load_packed(tooling_t *t, const pack_t *p, unsigned version) {
  char text[CONTENT_FILE_MAX];
  if (!bundle_get_text(p, CONTENT_ENTRY, text, sizeof(text)))
    return false;
  return reload_apply(&t->reload, &t->table, text, version);
}

/**
 * @brief Put a checked package and its table into use
 *
 * @param t state
 * @param next checked package
 * @return none
 */
static void commit(tooling_t *t, const pack_t *next) {
  t->bundle = *next;
  t->result = content_validate(&t->table);
}

/**
 * @brief Run one new text through every step
 *
 * @param t state
 * @param text content text
 * @param version version of the text
 * @return true when the content was replaced
 */
static bool run_steps(tooling_t *t, const char *text, unsigned version) {
  static pack_t next;
  t->reload.error = "text does not fit in the package";
  bool ok = round_trip(&next, text) && load_packed(t, &next, version);
  if (ok)
    commit(t, &next);
  return ok;
}

bool tooling_update(tooling_t *t, const char *text, unsigned version) {
  return version != t->reload.seen && run_steps(t, text, version);
}

bool tooling_build(tooling_t *t, const char *text) {
  tooling_init(t);
  return tooling_update(t, text, 1);
}

bool tooling_ready(const tooling_t *t) {
  return t->result.ok && t->table.count > 0;
}

const char *tooling_error(const tooling_t *t) { return t->reload.error; }
