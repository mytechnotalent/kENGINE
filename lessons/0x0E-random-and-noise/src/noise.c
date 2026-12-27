/**
 * @file noise.c
 * @brief 1D value noise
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

#include "noise.h"
#include <math.h>
#include <stdint.h>

/**
 * @brief Hash one lattice point into [0, 1)
 *
 * @param i lattice index
 * @param seed lattice seed
 * @return value in [0, 1)
 */
static float hash1(int i, uint32_t seed) {
  uint32_t h = (uint32_t)i * 374761393u + seed * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return (float)((h ^ (h >> 16)) >> 8) / 16777216.0f;
}

/**
 * @brief Smoothstep, easing 0 to 1 with zero slope at both ends
 *
 * @param t fraction in [0, 1]
 * @return eased fraction
 */
static float smooth(float t) { return t * t * (3.0f - 2.0f * t); }

float noise_value(float x, uint32_t seed) {
  int i = (int)floorf(x);
  float t = smooth(x - (float)i);
  float a = hash1(i, seed), b = hash1(i + 1, seed);
  return a + (b - a) * t;
}
