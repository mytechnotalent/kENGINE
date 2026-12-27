/**
 * @file inputbuf.c
 * @brief The input buffer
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

#include "inputbuf.h"

void buf_init(inputbuf_t *b) {
  b->head = 0;
  b->count = 0;
}

bool buf_push(inputbuf_t *b, int action, float lifetime) {
  if (b->count >= BUF_MAX || action < 0 || lifetime <= 0.0f)
    return false;
  b->items[(b->head + b->count) % BUF_MAX] = (buf_item_t){action, lifetime};
  ++b->count;
  return true;
}

/**
 * @brief Remove the item at a logical index, keeping order
 *
 * @param b buffer
 * @param i index from the oldest
 * @return none
 */
static void remove_at(inputbuf_t *b, int i) {
  for (int k = i; k < b->count - 1; ++k)
    b->items[(b->head + k) % BUF_MAX] = b->items[(b->head + k + 1) % BUF_MAX];
  --b->count;
}

void buf_age(inputbuf_t *b, float dt) {
  for (int i = 0; i < b->count; ++i)
    b->items[(b->head + i) % BUF_MAX].time -= dt;
  for (int i = b->count - 1; i >= 0; --i)
    if (b->items[(b->head + i) % BUF_MAX].time <= 0.0f)
      remove_at(b, i);
}

bool buf_has(const inputbuf_t *b, int action) {
  for (int i = 0; i < b->count; ++i)
    if (b->items[(b->head + i) % BUF_MAX].action == action)
      return true;
  return false;
}

/**
 * @brief Remove the item at a logical index, keeping order
 *
 * @param b buffer
 * @param i index from the oldest
 * @return none
 */

bool buf_consume(inputbuf_t *b, int action) {
  for (int i = 0; i < b->count; ++i)
    if (b->items[(b->head + i) % BUF_MAX].action == action)
      return remove_at(b, i), true;
  return false;
}

float buf_time(const inputbuf_t *b, int action) {
  for (int i = b->count - 1; i >= 0; --i)
    if (b->items[(b->head + i) % BUF_MAX].action == action)
      return b->items[(b->head + i) % BUF_MAX].time;
  return 0.0f;
}
