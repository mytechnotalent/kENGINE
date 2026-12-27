/**
 * @file palette.c
 * @brief Loading and querying color palettes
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

#include "palette.h"
#include "textfile.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Whether three channel values are legal
 *
 * @param r red
 * @param g green
 * @param b blue
 * @return true when all are in 0..255
 */
static bool rgb_ok(int r, int g, int b) {
  return r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255;
}

/**
 * @brief Parse one palette line
 *
 * @param p palette
 * @param line line text
 * @return none
 */
static void palette_line(palette_t *p, const char *line) {
  int r = 0, g = 0, b = 0;
  if (p->count >= PALETTE_MAX || sscanf(line, "%d %d %d", &r, &g, &b) != 3 ||
      !rgb_ok(r, g, b))
    return;
  p->colors[p->count++] =
      (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, 255};
}

/**
 * @brief Parse text into a palette, working on a copy
 *
 * @param p palette
 * @param text palette text, shorter than PALETTE_TEXT
 * @return none
 */
static void parse_text(palette_t *p, const char *text) {
  char copy[PALETTE_TEXT];
  snprintf(copy, sizeof(copy), "%s", text);
  p->count = 0;
  for (char *line = strtok(copy, "\n"); line; line = strtok(NULL, "\n"))
    palette_line(p, line);
}

bool palette_parse(palette_t *p, const char *text) {
  palette_t tmp = {0};
  if (strlen(text) < PALETTE_TEXT)
    parse_text(&tmp, text);
  if (tmp.count > 0)
    *p = tmp;
  return tmp.count > 0;
}

bool palette_load(palette_t *p, const char *path) {
  char text[PALETTE_TEXT + 1];
  if (file_read(path, text, sizeof(text)) < 0)
    return false;
  return palette_parse(p, text);
}

Color palette_at(const palette_t *p, int i) {
  if (i < 0 || i >= p->count)
    return BLANK;
  return p->colors[i];
}

int palette_wrap(const palette_t *p, int i) {
  if (p->count == 0)
    return 0;
  return (i % p->count + p->count) % p->count;
}

int palette_find(const palette_t *p, Color c) {
  for (int i = 0; i < p->count; ++i)
    if (p->colors[i].r == c.r && p->colors[i].g == c.g && p->colors[i].b == c.b)
      return i;
  return -1;
}
