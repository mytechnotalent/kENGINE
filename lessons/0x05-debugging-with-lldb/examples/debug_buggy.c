/**
 * @file debug_buggy.c
 * @brief Deliberately buggy version of debug.c for Lesson 0x05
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

#include "debug.h"
#include <stdio.h>

// Monsters used by the demo.
static mobj_t monsters[NUM_MONSTERS] = {
    {1, 100},
    {2, 50},
    {3, 25},
    {4, 10},
};

mobj_t *mobj_find(int id) {
  for (int i = 0; i < NUM_MONSTERS; ++i)
    if (monsters[i].id == id)
      return &monsters[i];
  return NULL;
}

// The deliberate bug: no NULL check on the result of mobj_find.
bool mobj_damage(int id, int amount) {
  mobj_t *m = mobj_find(id);
  m->hp -= amount;
  return true;
}

int debug_run(void) {
  mobj_t *m = mobj_find(2);
  printf("monster 2 starts with %d hp\n", m->hp);
  printf("damage 2: %d\n", mobj_damage(2, 10));
  printf("damage 99: %d\n", mobj_damage(99, 10));
  printf("monster 2 ends with %d hp\n", mobj_find(2)->hp);
  return 0;
}
