/**
 * @file scene.c
 * @brief The deferred scene switcher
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

#include "scene.h"

void scene_init(scene_state_t *s) {
  s->current = SCENE_MENU;
  s->pending = SCENE_COUNT;
}

void scene_request(scene_state_t *s, scene_id_t id) {
  if (id >= 0 && id < SCENE_COUNT)
    s->pending = id;
}

bool scene_apply(scene_state_t *s) {
  if (s->pending == SCENE_COUNT || (scene_id_t)s->pending == s->current) {
    s->pending = SCENE_COUNT;
    return false;
  }
  s->current = (scene_id_t)s->pending, s->pending = SCENE_COUNT;
  return true;
}

int scene_pending(const scene_state_t *s) { return s->pending; }

scene_id_t scene_current(const scene_state_t *s) { return s->current; }
