/**
 * @file review.c
 * @brief A checklist for one content text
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

#include "review.h"
#include "bundle.h"
#include "content_load.h"
#include "pack_io.h"
#include "validate.h"
#include <string.h>

// Entry name of the content text.
#define CONTENT_ENTRY "content.txt"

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
 * @brief Whether the text comes out of a package unchanged
 *
 * @param text content text
 * @return true when equal
 */
static bool bundle_ok(const char *text) {
  static pack_t p;
  char copy[CONTENT_FILE_MAX];
  if (!round_trip(&p, text))
    return false;
  bool out = bundle_get_text(&p, CONTENT_ENTRY, copy, sizeof(copy));
  return out && strcmp(copy, text) == 0;
}

/**
 * @brief Parse the text into a table
 *
 * @param out result
 * @param t empty table
 * @param text content text
 * @return none
 */
static void check_lines(review_t *out, content_table_t *t, const char *text) {
  load_report_t load = content_load_report(t, text);
  out->loaded = load.rows > 0 && load.bad == 0;
  out->count = load.rows;
  out->bad_line = load.first_bad;
}

/**
 * @brief Validate the finished table
 *
 * @param out result
 * @param t loaded table
 * @return none
 */
static void check_table(review_t *out, const content_table_t *t) {
  validate_result_t v = content_validate(t);
  out->valid = v.ok;
  out->error = v.error;
}

bool review_run(review_t *out, const char *text) {
  content_table_t t = {.count = 0};
  check_lines(out, &t, text);
  check_table(out, &t);
  out->bundled = bundle_ok(text);
  return out->loaded && out->valid && out->bundled;
}
