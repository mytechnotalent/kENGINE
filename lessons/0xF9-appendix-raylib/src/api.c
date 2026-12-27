/**
 * @file api.c
 * @brief Reads the functions out of the headers of raylib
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

#include "api.h"
#include "raylib.h"
#include "repo.h"
#include <stdio.h>
#include <string.h>

// Length of the words RLAPI and RMAPI with the space behind them.
#define MARK_LEN 6

/**
 * @brief What was read so far in one header
 */
typedef struct {
  const char *file;    // Name of the header.
  const char *comment; // Last comment line.
  const char *title;   // Title of a group without functions so far, or NULL.
  bool inside;         // True inside a block of comment lines.
} reader_t;

int api_find(const api_t *a, const char *name) {
  for (int i = 0; i < a->count; ++i)
    if (strcmp(a->rows[i].name, name) == 0)
      return i;
  return -1;
}

/**
 * @brief Remember a comment line that may be the title of a group
 *
 * raylib.h titles are used as they are. The other two headers write titles such
 * as "Functions Definition - Vector2 math"; every other comment there belongs
 * to a single function.
 *
 * @param r reader
 * @param line comment line
 * @return none
 */
static void note_title(reader_t *r, const char *line) {
  const char *dash = strstr(line, " - ");
  if (strcmp(r->file, "raylib.h") == 0)
    r->title = line;
  else if (dash != NULL && strstr(line, "Functions De") != NULL)
    r->title = dash + 3;
}

/**
 * @brief Start a new group when a title waits for its first function
 *
 * @param a list
 * @param r reader
 * @return none
 */
static void start_group(api_t *a, reader_t *r) {
  if (r->title == NULL || a->group_count >= GROUP_MAX)
    return;
  snprintf(a->groups[a->group_count++], GROUP_LEN, "%s: %s", r->file, r->title);
  r->title = NULL;
}

/**
 * @brief Read a comment line
 *
 * The first line of a block is a title. Lines of dashes are decoration.
 *
 * @param r reader
 * @param line line that starts with two slashes
 * @return none
 */
static void read_comment(reader_t *r, const char *line) {
  if (line[2] == '-')
    return;
  r->comment = line + 2 + strspn(line + 2, " ");
  if (!r->inside)
    note_title(r, r->comment);
  r->inside = true;
}

/**
 * @brief Copy a part of a line
 *
 * @param out destination
 * @param cap room in bytes
 * @param from first byte
 * @param to end, not included
 * @return none
 */
static void copy_part(char *out, int cap, const char *from, const char *to) {
  snprintf(out, (size_t)cap, "%.*s", (int)(to - from), from);
}

/**
 * @brief Start of the word before an opening parenthesis
 *
 * @param line line
 * @param open the parenthesis
 * @return first letter of the word
 */
static const char *word_start(const char *line, const char *open) {
  while (open > line && !strchr(" *", open[-1]))
    --open;
  return open;
}

/**
 * @brief Fill in one function
 *
 * @param f function, all zeros
 * @param line text behind RLAPI or RMAPI
 * @param open opening parenthesis of the parameters
 * @param other comment to use when the line has none
 * @return none
 */
static void fill(api_row_t *f, const char *line, const char *open,
                 const char *other) {
  const char *about = strstr(line, "// ");
  copy_part(f->name, sizeof(f->name), word_start(line, open), open);
  copy_part(f->signature, sizeof(f->signature), line, strchr(open, ')') + 1);
  snprintf(f->about, sizeof(f->about), "%s", about ? about + 3 : other);
}

/**
 * @brief Read a line that declares a function
 *
 * @param a list
 * @param r reader
 * @param line text behind RLAPI or RMAPI
 * @return none
 */
static void read_function(api_t *a, reader_t *r, const char *line) {
  const char *open = strchr(line, '(');
  if (!open || !strchr(open, ')') || a->count >= API_MAX)
    return;
  start_group(a, r);
  a->rows[a->count].group = a->group_count - 1;
  fill(&a->rows[a->count++], line, open, r->comment);
}

/**
 * @brief Read one line of a header
 *
 * @param a list
 * @param r reader
 * @param line line
 * @return none
 */
static void read_line(api_t *a, reader_t *r, const char *line) {
  bool comment = strncmp(line, "//", 2) == 0;
  if (comment)
    read_comment(r, line);
  if (strncmp(line, "RLAPI ", 6) == 0 || strncmp(line, "RMAPI ", 6) == 0)
    read_function(a, r, line + MARK_LEN);
  r->inside = comment && line[2] != '-';
}

void api_parse(api_t *a, const char *file, char *text) {
  reader_t r = {file, "", NULL, false};
  for (char *l = text_next_line(&text); l != NULL; l = text_next_line(&text))
    read_line(a, &r, l);
}

/**
 * @brief Read one header file
 *
 * @param a list
 * @param folder folder with the headers
 * @param file name of the header
 * @return false when it is missing
 */
static bool read_header(api_t *a, const char *folder, const char *file) {
  char *text = LoadFileText(TextFormat("%s/%s", folder, file));
  if (text == NULL)
    return false;
  api_parse(a, file, text);
  return UnloadFileText(text), true;
}

bool api_read(api_t *a, const char *folder) {
  return read_header(a, folder, "raylib.h") &&
         read_header(a, folder, "raymath.h") &&
         read_header(a, folder, "rlgl.h");
}
