/**
 * @file sky.c
 * @brief The parallax sky offsets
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

#include "sky.h"
#include <math.h>

/**
 * @brief Wrap a value into 0..size
 *
 * @param v value
 * @param size wrap length
 * @return wrapped value
 */
static float wrap(float v, float size) {
  float m = fmodf(v, size);
  return m < 0.0f ? m + size : m;
}

float sky_layer(float yaw, float walk, float depth, float size) {
  return wrap(yaw * SKY_SCALE + walk / depth * SKY_SCALE, size);
}

float sky_object(float bearing, float yaw) {
  float turn = wrap(bearing - yaw + SKY_TAU / 2.0f, SKY_TAU);
  return (turn - SKY_TAU / 2.0f) * SKY_SCALE;
}

float sky_drift(float base, float time, float speed, float size) {
  return wrap(base + time * speed, size);
}
