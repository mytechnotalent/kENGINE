/**
 * @file arm.c
 * @brief The camera boom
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

#include "arm.h"
#include "raymath.h"
#include <math.h>

void arm_init(arm_t *a, float desired, float min, float margin) {
  a->desired = fmaxf(desired, min);
  a->min = min;
  a->margin = margin;
  a->length = a->desired;
}

float arm_target(const arm_t *a, float hit) {
  float want = hit < 0.0f ? a->desired : hit - a->margin;
  return Clamp(want, 0.0f, a->desired);
}

void arm_update(arm_t *a, float hit, float dt) {
  float target = arm_target(a, hit);
  float t = 1.0f - expf(-ARM_OUT * (dt > 0.0f ? dt : 0.0f));
  if (target < a->length)
    a->length = target;
  else
    a->length += (target - a->length) * t;
}

Vector3 arm_eye(Vector3 target, Vector3 dir, const arm_t *a) {
  return Vector3Add(target, Vector3Scale(dir, a->length));
}
