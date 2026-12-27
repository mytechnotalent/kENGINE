/**
 * @file bag.c
 * @brief The bag of a player, without the bugs
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#include "bag.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void bag_init(bag_t *b, int hp) {
  memset(b, 0, sizeof(*b));
  b->hp = hp;
}

bool bag_add(bag_t *b, int item) {
  if (b->count >= BAG_SIZE)
    return false;
  b->items[b->count++] = item;
  return true;
}

char *bag_label(const bag_t *b) {
  char text[32];
  snprintf(text, sizeof(text), "%d of %d", b->count, BAG_SIZE);
  char *copy = malloc(strlen(text) + 1);
  if (copy != NULL)
    strcpy(copy, text);
  return copy;
}
