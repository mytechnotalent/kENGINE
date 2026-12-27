/**
 * @file lift.c
 * @brief The moving floor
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

#include "lift.h"
#include <math.h>

// How far feet may be from the platform and still stand on it.
#define TOUCH 0.05f

void lift_init(lift_t *l, float low, float high) {
  mover_init(&l->mover, low, high, 2.0f, 1.0f);
}

void lift_trigger(lift_t *l) { mover_trigger(&l->mover); }

bool lift_update(lift_t *l, float dt, float *delta) {
  float before = l->mover.height;
  mover_update(&l->mover, dt);
  *delta = l->mover.height - before;
  return *delta != 0.0f;
}

float lift_height(const lift_t *l) { return l->mover.height; }

bool lift_supports(const lift_t *l, float feet) {
  return fabsf(feet - l->mover.height) < TOUCH;
}
