/**
 * @file body.c
 * @brief The vertical body physics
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

#include "body.h"

/**
 * @brief Stop a body that reaches the ceiling
 *
 * @param b body
 * @param ceil ceiling height
 * @return none
 */
static void resolve_ceiling(body_t *b, float ceil) {
  if (b->z + BODY_HEIGHT <= ceil)
    return;
  b->z = ceil - BODY_HEIGHT;
  b->vz = b->vz > 0.0f ? 0.0f : b->vz;
}

void body_step(body_t *b, bounds_t s, float dt) {
  b->vz -= GRAVITY * dt;
  b->z += b->vz * dt;
  b->grounded = false;
  if (b->z <= s.floor)
    b->z = s.floor, b->vz = 0.0f, b->grounded = true;
  resolve_ceiling(b, s.ceil);
}

bool body_jump(body_t *b) {
  if (!b->grounded)
    return false;
  b->vz = JUMP, b->grounded = false;
  return true;
}

float body_eye(const body_t *b, float eye) { return b->z + eye; }
