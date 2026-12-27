/**
 * @file systems.c
 * @brief The ordered system list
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

#include "systems.h"
#include <string.h>

void systems_init(systems_t *s) { s->count = 0; }

int systems_find(const systems_t *s, const char *name) {
  for (int i = 0; i < s->count; ++i)
    if (strcmp(s->items[i].name, name) == 0)
      return i;
  return -1;
}

bool systems_add(systems_t *s, const system_t *sys) {
  if (s->count >= SYSTEMS_MAX || sys->name == NULL)
    return false;
  if (systems_find(s, sys->name) >= 0)
    return false;
  s->items[s->count++] = *sys;
  return true;
}

bool systems_set_active(systems_t *s, const char *name, bool on) {
  int i = systems_find(s, name);
  if (i < 0)
    return false;
  s->items[i].active = on;
  return true;
}

void systems_update(systems_t *s, float dt) {
  for (int i = 0; i < s->count; ++i)
    if (s->items[i].active && s->items[i].update)
      s->items[i].update(dt);
}

void systems_draw(systems_t *s) {
  for (int i = 0; i < s->count; ++i)
    if (s->items[i].active && s->items[i].draw)
      s->items[i].draw();
}

int systems_count(const systems_t *s) { return s->count; }
