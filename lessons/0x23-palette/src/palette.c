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

// Longest palette file, in bytes: 64 lines of 100 letters fit with room.
#define TEXT_MAX 8192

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
 * @brief Parse text into a palette, modifying it in place
 *
 * @param p palette
 * @param text palette text
 * @return none
 */
static void parse_text(palette_t *p, const char *text) {
  char copy[TEXT_MAX];
  p->count = 0;
  if (snprintf(copy, sizeof(copy), "%s", text) >= TEXT_MAX)
    return;
  for (char *line = strtok(copy, "\n"); line; line = strtok(NULL, "\n"))
    palette_line(p, line);
}

bool palette_parse(palette_t *p, const char *text) {
  palette_t tmp = {0};
  parse_text(&tmp, text);
  if (tmp.count == 0)
    return false;
  *p = tmp;
  return true;
}

bool palette_load(palette_t *p, const char *path) {
  char text[TEXT_MAX];
  int n = file_read(path, text, TEXT_MAX);
  if (n < 0 || n == TEXT_MAX - 1)
    return false;
  return palette_parse(p, text);
}

Color palette_at(const palette_t *p, int i) {
  if (i < 0 || i >= p->count)
    return BLANK;
  return p->colors[i];
}

int palette_find(const palette_t *p, Color c) {
  for (int i = 0; i < p->count; ++i)
    if (p->colors[i].r == c.r && p->colors[i].g == c.g && p->colors[i].b == c.b)
      return i;
  return -1;
}

/**
 * @brief Squared RGB distance between two colors
 *
 * @param a first color
 * @param b second color
 * @return squared distance
 */
static long dist2(Color a, Color b) {
  long dr = (long)a.r - b.r, dg = (long)a.g - b.g, db = (long)a.b - b.b;
  return dr * dr + dg * dg + db * db;
}

/**
 * @brief Best candidate so far
 */
typedef struct {
  int index; // Best index, -1 before the first.
  long dist; // Best squared distance.
} nearest_t;

/**
 * @brief Consider one candidate
 *
 * @param n best so far
 * @param i candidate index
 * @param d candidate squared distance
 * @return none
 */
static void consider(nearest_t *n, int i, long d) {
  if (n->index < 0 || d < n->dist)
    n->index = i, n->dist = d;
}

int palette_nearest(const palette_t *p, Color c) {
  nearest_t n = {-1, 0};
  for (int i = 0; i < p->count; ++i)
    consider(&n, i, dist2(p->colors[i], c));
  return n.index;
}

void palette_swap(palette_t *p, int a, int b) {
  if (a < 0 || b < 0 || a >= p->count || b >= p->count)
    return;
  Color t = p->colors[a];
  p->colors[a] = p->colors[b], p->colors[b] = t;
}

void palette_copy(palette_t *dst, const palette_t *src) { *dst = *src; }

/**
 * @brief Blend one channel
 *
 * @param a start value
 * @param b end value
 * @param t blend amount
 * @return blended byte
 */
static unsigned char mix(unsigned char a, unsigned char b, float t) {
  float v = (float)a + ((float)b - (float)a) * t;
  return (unsigned char)(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

Color palette_blend(Color a, Color b, float t) {
  return (Color){mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), 255};
}

void palette_tint(palette_t *p, Color tint, float amount) {
  for (int i = 0; i < p->count; ++i)
    p->colors[i] = palette_blend(p->colors[i], tint, amount);
}
