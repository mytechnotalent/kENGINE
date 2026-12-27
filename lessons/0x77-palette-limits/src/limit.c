/**
 * @file limit.c
 * @brief Palette limiting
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "limit.h"
#include <math.h>

/**
 * @brief Squared RGB distance
 *
 * @param a first color
 * @param b second color
 * @return squared distance
 */
static float dist2(const Color *a, const Color *b) {
  float dr = (float)a->r - (float)b->r, dg = (float)a->g - (float)b->g;
  float db = (float)a->b - (float)b->b;
  return dr * dr + dg * dg + db * db;
}

/**
 * @brief Keep the best candidate
 *
 * @param i candidate index
 * @param d its distance
 * @param best best index, updated
 * @param bd best distance, updated
 * @return none
 */
static void consider(int i, float d, int *best, float *bd) {
  if (d < *bd)
    *best = i, *bd = d;
}

int limit_nearest(const Color *pal, int pn, Color c) {
  int best = 0;
  float bd = 1e30f;
  for (int i = 0; i < pn; ++i)
    consider(i, dist2(&pal[i], &c), &best, &bd);
  return best;
}

/**
 * @brief Running totals while scanning pixels
 */
typedef struct {
  bool hit[LIMIT_PAL]; // Entries used.
  float sum;           // Distance sum.
  float max;           // Worst distance.
  int off;             // Off-palette pixels.
} acc_t;

/**
 * @brief Fold one pixel into the totals
 *
 * @param a totals
 * @param pal palette
 * @param pn count
 * @param c pixel
 * @return none
 */
static void add_pixel(acc_t *a, const Color *pal, int pn, Color c) {
  int k = limit_nearest(pal, pn, c);
  float d = sqrtf(dist2(&pal[k], &c));
  a->hit[k] = true, a->sum += d, a->off += d > 0.0f;
  if (d > a->max)
    a->max = d;
}

/**
 * @brief Number of palette entries used
 *
 * @param a totals
 * @param pn count
 * @return used entries
 */
static int count_hits(const acc_t *a, int pn) {
  int n = 0;
  for (int i = 0; i < pn; ++i)
    n += a->hit[i];
  return n;
}

/**
 * @brief Fill the metrics from the totals
 *
 * @param a totals
 * @param n pixels
 * @param pn palette entries
 * @param s metrics, written
 * @return none
 */
static void summarize(const acc_t *a, int n, int pn, limit_stats_t *s) {
  s->off = a->off, s->max_err = a->max;
  s->mean_err = n > 0 ? a->sum / (float)n : 0.0f;
  s->used = count_hits(a, pn);
}

limit_stats_t limit_analyze(const Color *img, int n, const Color *pal, int pn) {
  acc_t a = {0};
  limit_stats_t s;
  for (int i = 0; i < n; ++i)
    add_pixel(&a, pal, pn, img[i]);
  summarize(&a, n, pn, &s);
  return s;
}

void limit_reduce(Color *img, int n, const Color *pal, int pn) {
  for (int i = 0; i < n; ++i)
    img[i] = pal[limit_nearest(pal, pn, img[i])];
}
