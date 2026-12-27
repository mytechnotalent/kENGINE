/**
 * @file secrets.c
 * @brief Secret tracking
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

#include "secrets.h"

void secrets_init(secrets_t *s) {
  for (int i = 0; i < SECRET_MAX; ++i)
    s->secret[i] = false, s->found[i] = false;
  s->total = 0, s->hits = 0;
}

bool secrets_mark(secrets_t *s, int id) {
  if (id <= 0 || id >= SECRET_MAX || s->secret[id])
    return false;
  s->secret[id] = true, ++s->total;
  return true;
}

bool secrets_enter(secrets_t *s, int id) {
  if (id <= 0 || id >= SECRET_MAX || !s->secret[id] || s->found[id])
    return false;
  s->found[id] = true, ++s->hits;
  return true;
}

float secrets_fraction(const secrets_t *s) {
  return s->total > 0 ? (float)s->hits / (float)s->total : 0.0f;
}
