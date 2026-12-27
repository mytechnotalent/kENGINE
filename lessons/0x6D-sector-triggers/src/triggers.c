/**
 * @file triggers.c
 * @brief The trigger table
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

#include "triggers.h"

void triggers_init(triggers_t *t) { t->count = 0; }

bool triggers_add(triggers_t *t, trigger_t tr) {
  if (t->count >= TRIGGER_MAX || tr.tag < 0 || tr.action < 0)
    return false;
  t->list[t->count++] = tr;
  return true;
}

/**
 * @brief Whether one trigger matches and may fire
 *
 * @param tr trigger
 * @param kind event kind
 * @param tag event tag
 * @return true when it fires
 */
static bool fire_one(trigger_t *tr, trigger_kind_t kind, int tag) {
  if (tr->kind != kind || tr->tag != tag || (tr->once && tr->fired))
    return false;
  tr->fired = true;
  return true;
}

int triggers_fire(triggers_t *t, trigger_kind_t kind, int tag, int *actions,
                  int max) {
  int n = 0;
  for (int i = 0; i < t->count; ++i)
    if (n < max && fire_one(&t->list[i], kind, tag))
      actions[n++] = t->list[i].action;
  return n;
}

bool triggers_enter(int *last, int tag) {
  bool entered = tag != *last && tag != 0;
  *last = tag;
  return entered;
}
