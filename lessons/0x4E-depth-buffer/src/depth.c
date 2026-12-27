/**
 * @file depth.c
 * @brief Depth-test and depth-precision helpers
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

#include "depth.h"

bool depth_test(depth_func_t fn, float incoming, float stored) {
  static const int RANGE[][2] = {{1, 0}, {-1, -1}, {0, 0}, {-1, 0},
                                 {1, 1}, {0, 1},   {-9, 9}};
  if (fn < 0 || fn >= DEPTH_FUNCS)
    return false;
  int cmp = incoming < stored ? -1 : (incoming > stored ? 1 : 0);
  return cmp >= RANGE[fn][0] && cmp <= RANGE[fn][1];
}

float depth_linearize(float d, float near, float far) {
  return near * far / (far - d * (far - near));
}

float depth_from_view(float z, float near, float far) {
  return (1.0f - near / z) * far / (far - near);
}
