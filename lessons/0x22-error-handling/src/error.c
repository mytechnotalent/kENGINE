/**
 * @file error.c
 * @brief Error codes and settings parsing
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
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "error.h"
#include "textfile.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

// Smallest and largest accepted dimension.
#define DIM_MIN 1
#define DIM_MAX 9999
// Buffer for the settings file.
#define SETTINGS_MAX 1024
// Longest value on one line, plus the ending zero.
#define VALUE_MAX 32

// Settings file contents, single-threaded.
static char text[SETTINGS_MAX];

bool err_ok(err_t e) { return e == ERR_NONE; }

const char *err_name(err_t e) {
  static const char *NAMES[ERR_COUNT] = {"none", "io", "parse", "range",
                                         "memory"};
  if (e < 0 || e >= ERR_COUNT)
    return "?";
  return NAMES[e];
}

const char *err_text(err_t e) {
  static const char *TEXTS[ERR_COUNT] = {
      "no error", "cannot read the file", "expected a number",
      "number out of range", "out of memory"};
  if (e < 0 || e >= ERR_COUNT)
    return "unknown error";
  return TEXTS[e];
}

/**
 * @brief Whether only whitespace follows a parsed number
 *
 * @param start start of the text
 * @param end where strtol stopped
 * @return true when the whole text was consumed
 */
static bool whole_number(const char *start, char *end) {
  while (isspace((unsigned char)*end))
    ++end;
  return end != start && *end == '\0';
}

/**
 * @brief Range-check a parsed number and store it
 *
 * @param v parsed value
 * @param out receives the value
 * @return ERR_NONE or ERR_RANGE
 */
static err_t checked(long v, int *out) {
  if (v < DIM_MIN || v > DIM_MAX)
    return ERR_RANGE;
  *out = (int)v;
  return ERR_NONE;
}

err_t parse_dim(const char *text, int *out) {
  char *end;
  long v = strtol(text, &end, 10);
  if (!whole_number(text, end))
    return ERR_PARSE;
  return checked(v, out);
}

/**
 * @brief Step over spaces and tabs
 *
 * @param s text
 * @return first character that is neither
 */
static const char *skip_blank(const char *s) { return s + strspn(s, " \t"); }

/**
 * @brief The value on one line, when the line starts with the whole key
 *
 * @param line start of the line
 * @param key key to match
 * @return text after the equals sign, or NULL when the key is not here
 */
static const char *value_on(const char *line, const char *key) {
  size_t n = strlen(key);
  line = skip_blank(line);
  if (strncmp(line, key, n) != 0)
    return NULL;
  line = skip_blank(line + n);
  return *line == '=' ? line + 1 : NULL;
}

/**
 * @brief Look for a key at the start of every line
 *
 * @param text whole file
 * @param key key to find
 * @return its value, or NULL when no line has the key
 */
static const char *find_value(const char *text, const char *key) {
  const char *value = value_on(text, key);
  while (value == NULL && (text = strchr(text, '\n')) != NULL)
    value = value_on(++text, key);
  return value;
}

/**
 * @brief Read one "key = value" line
 *
 * @param text whole file
 * @param key key to find
 * @param out receives the value
 * @return error code
 */
static err_t read_field(const char *text, const char *key, int *out) {
  char value[VALUE_MAX] = {0};
  const char *at = find_value(text, key);
  if (at == NULL || strcspn(at, "\n") >= VALUE_MAX)
    return ERR_PARSE;
  memcpy(value, at, strcspn(at, "\n"));
  return parse_dim(value, out);
}

/**
 * @brief Read the settings file into the static buffer
 *
 * @param path file path
 * @return ERR_NONE or ERR_IO
 */
static err_t read_text(const char *path) {
  if (file_read(path, text, sizeof(text)) < 0)
    return ERR_IO;
  return ERR_NONE;
}

/**
 * @brief Read width, then height, stopping at the first error
 *
 * @param s receives the values
 * @return error code
 */
static err_t read_both(settings_t *s) {
  err_t e = read_field(text, "width", &s->width);
  return e == ERR_NONE ? read_field(text, "height", &s->height) : e;
}

err_t settings_load(settings_t *out, const char *path) {
  settings_t loaded = {0};
  err_t e = read_text(path);
  e = e == ERR_NONE ? read_both(&loaded) : e;
  if (e == ERR_NONE)
    *out = loaded;
  return e;
}
