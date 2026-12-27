/**
 * @file sprites.c
 * @brief The billboard list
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

#include "sprites.h"
#include "raymath.h"

void sprites_init(sprites_t *s) { s->count = 0; }

bool sprites_add(sprites_t *s, sprite_t item) {
  if (s->count >= SPRITES_MAX)
    return false;
  s->items[s->count++] = item;
  return true;
}

void sprites_update_dist(sprites_t *s, Vector3 eye) {
  for (int i = 0; i < s->count; ++i)
    s->items[i].dist2 = Vector3DistanceSqr(s->items[i].pos, eye);
}

/**
 * @brief Move one sprite into its sorted place
 *
 * @param s sprites
 * @param i index of the sprite to insert
 * @return none
 */
static void insert(sprites_t *s, int i) {
  sprite_t key = s->items[i];
  int j = i - 1;
  while (j >= 0 && s->items[j].dist2 < key.dist2)
    s->items[j + 1] = s->items[j], --j;
  s->items[j + 1] = key;
}

void sprites_sort(sprites_t *s) {
  for (int i = 1; i < s->count; ++i)
    insert(s, i);
}

bool sprites_in_front(const sprite_t *s, Vector3 eye, Vector3 forward) {
  Vector3 to = Vector3Subtract(s->pos, eye);
  return Vector3DotProduct(to, forward) > 0.0f;
}
