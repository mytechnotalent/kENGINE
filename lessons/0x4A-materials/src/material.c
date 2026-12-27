/**
 * @file material.c
 * @brief Material state and draw sorting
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

#include "material.h"

material_t material_make(int shader, int texture, int blend, bool cull,
                         Color tint) {
  return (material_t){shader, texture, blend, cull, tint};
}

bool material_equal(material_t a, material_t b) {
  return a.shader == b.shader && a.texture == b.texture && a.blend == b.blend &&
         a.cull == b.cull && ColorIsEqual(a.tint, b.tint);
}

bool material_less(material_t a, material_t b) {
  int x[] = {a.shader, a.texture, a.blend, a.cull};
  int y[] = {b.shader, b.texture, b.blend, b.cull};
  for (int i = 0; i < 4; ++i)
    if (x[i] != y[i])
      return x[i] < y[i];
  return false;
}

bool material_batches(material_t a, material_t b) {
  return !material_less(a, b) && !material_less(b, a);
}

/**
 * @brief Move one draw into its sorted place
 *
 * @param items draws
 * @param i index to insert
 * @return none
 */
static void insert(draw_t *items, int i) {
  draw_t key = items[i];
  int j = i - 1;
  while (j >= 0 && material_less(key.mat, items[j].mat))
    items[j + 1] = items[j], --j;
  items[j + 1] = key;
}

void draws_sort(draw_t *items, int n) {
  for (int i = 1; i < n; ++i)
    insert(items, i);
}

int draws_batches(const draw_t *items, int n) {
  int batches = n > 0 ? 1 : 0;
  for (int i = 1; i < n; ++i)
    if (!material_batches(items[i - 1].mat, items[i].mat))
      ++batches;
  return batches;
}

/**
 * @brief Scale one channel
 *
 * @param v channel
 * @param k multiplier
 * @return clamped channel
 */
static unsigned char scale(unsigned char v, float k) {
  float f = (float)v * k;
  return (unsigned char)(f < 0.0f ? 0.0f : (f > 255.0f ? 255.0f : f));
}

Color material_shade(material_t m, Color c) {
  return (Color){scale(c.r, (float)m.tint.r / 255.0f),
                 scale(c.g, (float)m.tint.g / 255.0f),
                 scale(c.b, (float)m.tint.b / 255.0f), c.a};
}
