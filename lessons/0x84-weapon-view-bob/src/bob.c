/**
 * @file bob.c
 * @brief The weapon view bob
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

#include "bob.h"
#include <math.h>

void bob_init(bob_t *b) {
  b->phase = 0.0f;
  b->amount = 0.0f;
}

/**
 * @brief Strength the speed asks for
 *
 * @param speed movement speed
 * @return 0..1
 */
static float sway_target(float speed) {
  float t = speed / BOB_FULL_SPEED;
  return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}

void bob_update(bob_t *b, float speed, float dt) {
  b->phase += speed * dt * BOB_PHASE;
  float step = BOB_EASE * dt;
  b->amount += (sway_target(speed) - b->amount) * (step > 1.0f ? 1.0f : step);
}

Vector2 bob_offset(const bob_t *b) {
  float x = sinf(b->phase) * BOB_X * b->amount;
  float y = (cosf(2.0f * b->phase) - 1.0f) * 0.5f * BOB_Y * b->amount;
  return (Vector2){x, y};
}
