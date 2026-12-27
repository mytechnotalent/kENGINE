/**
 * @file page.c
 * @brief Growing text, printed or placed between two markers
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "page.h"
#include "raylib.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void page_add(page_t *p, const char *format, ...) {
  va_list args;
  va_start(args, format);
  int room = PAGE_MAX - p->length;
  int n = vsnprintf(p->text + p->length, (size_t)room, format, args);
  va_end(args), p->cut = p->cut || n < 0 || n >= room;
  p->length += p->cut ? (int)strlen(p->text + p->length) : n;
}

/**
 * @brief Find the text right after a marker line, or the marker itself
 *
 * @param text document
 * @param word begin or end
 * @param name NAME in the marker
 * @return place, or NULL when the marker is missing
 */
static const char *find_marker(const char *text, const char *word,
                               const char *name) {
  char marker[128];
  snprintf(marker, sizeof(marker), "<!-- %s %s -->\n", word, name);
  const char *at = strstr(text, marker);
  return at && strcmp(word, "begin") == 0 ? at + strlen(marker) : at;
}

/**
 * @brief Write a document with a page between two places
 *
 * @param p page
 * @param path document
 * @param head text that starts with the part before the page
 * @param size length of that part in bytes
 * @param tail text of the document after the page
 * @return true when every byte was written
 */
static bool write_parts(const page_t *p, const char *path, const char *head,
                        int size, const char *tail) {
  FILE *f = fopen(path, "wb");
  if (f == NULL)
    return false;
  bool ok = fprintf(f, "%.*s%s%s", size, head, p->text, tail) >= 0;
  return fclose(f) == 0 && ok;
}

/**
 * @brief Cut a document at its markers and write it with the new page
 *
 * @param p page
 * @param path document
 * @param text the document as read
 * @param name NAME in the markers
 * @return true on success
 */
static bool splice_text(const page_t *p, const char *path, const char *text,
                        const char *name) {
  const char *from = find_marker(text, "begin", name);
  const char *to = from ? find_marker(from, "end", name) : NULL;
  if (to == NULL || p->cut)
    return false;
  return write_parts(p, path, text, (int)(from - text), to);
}

bool page_splice(const page_t *p, const char *path, const char *name) {
  char *text = LoadFileText(path);
  bool ok = text != NULL && splice_text(p, path, text, name);
  UnloadFileText(text);
  return ok;
}

bool page_show(const page_t *p, const char *path, const char *name) {
  if (path != NULL)
    return page_splice(p, path, name);
  return printf("%s", p->text) >= 0 && !p->cut;
}
