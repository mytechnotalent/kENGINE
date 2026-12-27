/**
 * @file palette.c
 * @brief The shared palette: 4x4x4 cube, nearest color and export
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

#include "palette.h"
#include <stdio.h>

/**
 * @brief Fill one entry of the color cube
 *
 * @param p palette
 * @param i entry number, 0 to 63
 * @return none
 */
static void fill_color(palette_t *p, int i) {
  int r = (i / 16) * 85;
  int g = ((i / 4) % 4) * 85;
  int b = (i % 4) * 85;
  p->colors[i] =
      (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, 255};
}

void palette_init(palette_t *p) {
  p->count = PALETTE_MAX;
  for (int i = 0; i < PALETTE_MAX; ++i)
    fill_color(p, i);
  p->colors[PALETTE_CLEAR] = BLANK;
  p->colors[PALETTE_BLACK] = BLACK;
}

int palette_count(const palette_t *p) { return p->count; }

Color palette_color(const palette_t *p, int i) {
  if (i < 0 || i >= p->count)
    return BLANK;
  return p->colors[i];
}

/**
 * @brief Squared distance between an entry and a color
 *
 * @param p palette
 * @param i entry number
 * @param c color
 * @return red, green and blue differences squared and added
 */
static int color_dist(const palette_t *p, int i, Color c) {
  int dr = p->colors[i].r - c.r;
  int dg = p->colors[i].g - c.g;
  int db = p->colors[i].b - c.b;
  return dr * dr + dg * dg + db * db;
}

int palette_find(const palette_t *p, Color c) {
  for (int i = 0; i < p->count; ++i)
    if (p->colors[i].a == c.a && color_dist(p, i, c) == 0)
      return i;
  return -1;
}

/**
 * @brief Find the closest entry, leaving out the transparent one
 *
 * @param p palette
 * @param c color
 * @return entry number
 */
static int nearest_solid(const palette_t *p, Color c) {
  int best = PALETTE_BLACK;
  for (int i = best; i < p->count; ++i)
    if (color_dist(p, i, c) < color_dist(p, best, c))
      best = i;
  return best;
}

int palette_nearest(const palette_t *p, Color c) {
  if (p->count == 0)
    return -1;
  return c.a == 0 ? PALETTE_CLEAR : nearest_solid(p, c);
}

/**
 * @brief Write the header and every entry
 *
 * @param p palette
 * @param f open file
 * @return none
 */
static void write_gpl(const palette_t *p, FILE *f) {
  fprintf(f, "GIMP Palette\nName: kENGINE\nColumns: 16\n#\n");
  for (int i = 0; i < p->count; ++i)
    fprintf(f, "%3d %3d %3d %d\n", p->colors[i].r, p->colors[i].g,
            p->colors[i].b, i);
}

bool palette_save_gpl(const palette_t *p, const char *path) {
  FILE *f = fopen(path, "w");
  if (!f)
    return false;
  write_gpl(p, f);
  bool ok = !ferror(f);
  return fclose(f) == 0 && ok;
}
