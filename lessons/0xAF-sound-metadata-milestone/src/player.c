/**
 * @file player.c
 * @brief Play requests gated by load state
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

#include "player.h"

void player_init(sfx_player_t *p, const sfx_manifest_t *m) {
  p->count = m->count;
  for (int i = 0; i < p->count; ++i)
    p->plays[i] = 0;
}

/**
 * @brief Whether a slot exists and is loaded
 *
 * @param p player
 * @param l loader
 * @param i slot index
 * @return true when it may play
 */
static bool can_play(const sfx_player_t *p, const sfx_loader_t *l, int i) {
  if (i < 0 || i >= p->count)
    return false;
  return loader_status(l, i) == SFX_LOADED;
}

bool player_play(sfx_player_t *p, const sfx_manifest_t *m,
                 const sfx_loader_t *l, const char *name) {
  int i = sfx_find(m, name);
  if (!can_play(p, l, i))
    return false;
  p->plays[i]++;
  return true;
}

int player_plays(const sfx_player_t *p, int index) {
  if (index < 0 || index >= p->count)
    return 0;
  return p->plays[index];
}

int player_total(const sfx_player_t *p) {
  int n = 0;
  for (int i = 0; i < p->count; ++i)
    n += p->plays[i];
  return n;
}
