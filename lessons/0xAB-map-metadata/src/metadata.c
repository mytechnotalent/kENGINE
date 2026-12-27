/**
 * @file metadata.c
 * @brief Map metadata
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

#include "metadata.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Copy text into a bounded field
 *
 * @param dst destination
 * @param src source
 * @return none
 */
static void copy_text(char *dst, const char *src) {
  if (src == NULL)
    src = "";
  snprintf(dst, META_TEXT, "%s", src);
}

void meta_init(map_meta_t *m) {
  copy_text(m->name, "untitled");
  copy_text(m->author, "unknown");
  m->version = 1;
  m->par_time = 0;
}

void meta_set_name(map_meta_t *m, const char *name) {
  copy_text(m->name, name);
}

void meta_set_author(map_meta_t *m, const char *author) {
  copy_text(m->author, author);
}

void meta_set_info(map_meta_t *m, int version, int par_time) {
  m->version = version;
  m->par_time = par_time;
}

/**
 * @brief Whether a text field is usable
 *
 * @param text text
 * @return true when non-empty
 */
static bool text_ok(const char *text) {
  return text != NULL && text[0] != '\0';
}

bool meta_valid(const map_meta_t *m) {
  return text_ok(m->name) && text_ok(m->author) && m->version >= 1 &&
         m->par_time >= 0;
}

/**
 * @brief Name of the first numeric problem
 *
 * @param m metadata
 * @return message or NULL
 */
static const char *number_error(const map_meta_t *m) {
  if (m->version < 1)
    return "bad version";
  return m->par_time < 0 ? "bad par time" : NULL;
}

const char *meta_error(const map_meta_t *m) {
  if (!text_ok(m->name))
    return "missing name";
  if (!text_ok(m->author))
    return "missing author";
  const char *err = number_error(m);
  return err ? err : "ok";
}
