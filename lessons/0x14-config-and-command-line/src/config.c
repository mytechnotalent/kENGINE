/**
 * @file config.c
 * @brief The settings table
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

#include "config.h"
#include "textfile.h"
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

// Maximum config file size in bytes.
#define CONFIG_MAX 4096
// Maximum lines in a config file.
#define CONFIG_LINES 128

/**
 * @brief One recognized setting
 */
typedef struct {
  const char *name; // Key in the file or after --.
  size_t offset;    // Field offset in config_t.
  bool is_float;    // Field type.
  float min, max;   // Allowed range.
} config_key_t;

// Every setting, in display order.
static const config_key_t KEYS[] = {
    {"width", offsetof(config_t, width), false, 320.0f, 3840.0f},
    {"height", offsetof(config_t, height), false, 240.0f, 2160.0f},
    {"fps", offsetof(config_t, fps), false, 10.0f, 240.0f},
    {"speed", offsetof(config_t, speed), true, 30.0f, 1000.0f},
};
// Number of recognized settings.
#define KEY_COUNT (int)(sizeof(KEYS) / sizeof(KEYS[0]))

/**
 * @brief Parse a whole string as a whole number
 *
 * @param s text
 * @param out parsed value
 * @return true when the whole string is a number
 */
static bool parse_int(const char *s, long *out) {
  char *end;
  long v = strtol(s, &end, 10);
  if (end == s || *end != '\0')
    return false;
  *out = v;
  return true;
}

/**
 * @brief Parse a whole string as a finite float
 *
 * @param s text
 * @param out parsed value
 * @return true when the whole string is a number
 */
static bool parse_float(const char *s, float *out) {
  char *end;
  float v = strtof(s, &end);
  if (end == s || *end != '\0' || !isfinite(v))
    return false;
  *out = v;
  return true;
}

/**
 * @brief Store an int, clamped to its range
 *
 * @param field field address
 * @param v text value
 * @param min lowest allowed
 * @param max highest allowed
 * @return true when the value parsed
 */
static bool set_int(void *field, const char *v, int min, int max) {
  long n;
  if (!parse_int(v, &n))
    return false;
  *(int *)field = n < min ? min : (n > max ? max : (int)n);
  return true;
}

/**
 * @brief Store a float, clamped to its range
 *
 * @param field field address
 * @param v text value
 * @param min lowest allowed
 * @param max highest allowed
 * @return true when the value parsed
 */
static bool set_float(void *field, const char *v, float min, float max) {
  float n;
  if (!parse_float(v, &n))
    return false;
  *(float *)field = n < min ? min : (n > max ? max : n);
  return true;
}

/**
 * @brief Store one value into its field
 *
 * @param c settings
 * @param k setting description
 * @param v text value
 * @return true when the value parsed
 */
static bool set_value(config_t *c, const config_key_t *k, const char *v) {
  void *field = (char *)c + k->offset;
  if (k->is_float)
    return set_float(field, v, k->min, k->max);
  return set_int(field, v, (int)k->min, (int)k->max);
}

config_t config_default(void) { return (config_t){800, 450, 60, 240.0f}; }

bool config_set(config_t *c, const char *key, const char *value) {
  for (int i = 0; i < KEY_COUNT; ++i)
    if (strcmp(key, KEYS[i].name) == 0)
      return set_value(c, &KEYS[i], value);
  return false;
}

/**
 * @brief Apply one "key = value" line
 *
 * @param c settings
 * @param line mutable line
 * @return none
 */
static void config_line(config_t *c, char *line) {
  char *eq = strchr(line, '=');
  if (eq == NULL || line[0] == '#')
    return;
  *eq = '\0';
  text_trim(line), text_trim(eq + 1);
  config_set(c, line, eq + 1);
}

void config_load(config_t *c, const char *path) {
  char text[CONFIG_MAX], *lines[CONFIG_LINES];
  if (file_read(path, text, sizeof(text)) < 0)
    return;
  int n = text_lines(text, lines, CONFIG_LINES);
  for (int i = 0; i < n; ++i)
    config_line(c, lines[i]);
}

/**
 * @brief Apply the argument pair at the front of a list
 *
 * @param c settings
 * @param left arguments left, at least 1
 * @param argv first argument left
 * @return arguments used up: 2 for a good pair, otherwise 1
 */
static int config_pair(config_t *c, int left, char **argv) {
  if (left < 2 || strncmp(argv[0], "--", 2) != 0)
    return 1;
  return config_set(c, argv[0] + 2, argv[1]) ? 2 : 1;
}

void config_args(config_t *c, int argc, char **argv) {
  int i = 1;
  while (i < argc)
    i += config_pair(c, argc - i, argv + i);
}
