/**
 * @file padmap.c
 * @brief Action mapping across devices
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

#include "padmap.h"
#include "inputdev.h"
#include <math.h>

/**
 * @brief Clamp a value to -1..1
 *
 * @param v value
 * @return clamped value
 */
static float clamp1(float v) {
  return v < -1.0f ? -1.0f : (v > 1.0f ? 1.0f : v);
}

float pad_merge(float a, float b) { return fabsf(a) >= fabsf(b) ? a : b; }

float binding_value(const binding_t *b, const raw_t *r, float dead) {
  if (b->src == SRC_KEY)
    return b->key >= 0 && b->key < MAP_ACTIONS ? clamp1(r->keys[b->key]) : 0.0f;
  if (b->src == SRC_TRIGGER)
    return (clamp1(r->trigger) + 1.0f) * 0.5f;
  Vector2 s = stick_deadzone(r->stick.x, r->stick.y, dead);
  return b->src == SRC_STICK_X ? s.x : s.y;
}

/**
 * @brief Store a value into its action, merging duplicates
 *
 * @param out mapped values
 * @param b binding
 * @param v value
 * @return none
 */
static void apply(mapped_t *out, const binding_t *b, float v) {
  if (b->action < 0 || b->action >= MAP_ACTIONS)
    return;
  out->value[b->action] = pad_merge(out->value[b->action], v);
}

void map_actions(mapped_t *out, const binding_t *bindings, int n,
                 const raw_t *r, float dead) {
  for (int i = 0; i < MAP_ACTIONS; ++i)
    out->value[i] = 0.0f;
  for (int i = 0; i < n; ++i)
    apply(out, &bindings[i], binding_value(&bindings[i], r, dead));
}
