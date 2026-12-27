/**
 * @file stats.c
 * @brief The module under test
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

#include "stats.h"

float stats_avg(const float *v, int n) {
  float sum = 0.0f;
  for (int i = 0; i < n; ++i)
    sum += v[i];
  return n > 0 ? sum / (float)n : 0.0f;
}

float stats_min(const float *v, int n) {
  float m = n > 0 ? v[0] : 0.0f;
  for (int i = 1; i < n; ++i)
    if (v[i] < m)
      m = v[i];
  return m;
}

float stats_max(const float *v, int n) {
  float m = n > 0 ? v[0] : 0.0f;
  for (int i = 1; i < n; ++i)
    if (v[i] > m)
      m = v[i];
  return m;
}

float stats_clamp(float v, float lo, float hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
