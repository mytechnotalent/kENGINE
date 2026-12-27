/**
 * @file locks.c
 * @brief Keys and locked doors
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

#include "locks.h"

void keys_init(keys_t *k) { k->keys = 0; }

/**
 * @brief Bit for a key kind
 *
 * @param key kind
 * @return bit, 0 for none or invalid
 */
static unsigned bit(key_kind_t key) {
  if (key <= KEY_NONE || key >= KEY_KINDS)
    return 0;
  return 1u << (unsigned)key;
}

bool keys_add(keys_t *k, key_kind_t key) {
  unsigned b = bit(key);
  if (b == 0 || (k->keys & b))
    return false;
  k->keys |= b;
  return true;
}

bool keys_has(const keys_t *k, key_kind_t key) {
  unsigned b = bit(key);
  return b != 0 && (k->keys & b) != 0;
}

bool door_try(door_t *d, const keys_t *k) {
  if (d->open)
    return false;
  if (d->need != KEY_NONE && !keys_has(k, d->need))
    return false;
  d->open = true;
  return true;
}
