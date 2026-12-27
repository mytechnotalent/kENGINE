/**
 * @file light_test.c
 * @brief Tests for the light helpers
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

#include "light.h"
#include <assert.h>

/**
 * @brief Attenuation shrinks with distance and clamps
 *
 * @param none
 * @return none
 */
static void test_attenuate(void) {
  assert(light_attenuate(255, 0.0f, 2.0f) == 255);
  assert(light_attenuate(255, 10.0f, 2.0f) == 235);
  assert(light_attenuate(255, 1000.0f, 2.0f) == 0);
  assert(light_attenuate(100, -5.0f, 2.0f) == 110);
}

/**
 * @brief Applying a level scales RGB and keeps alpha
 *
 * @param none
 * @return none
 */
static void test_apply(void) {
  Color c = {200, 100, 50, 128};
  assert(light_apply(c, 255).r == 200);
  Color dark = light_apply(c, 0);
  assert(dark.r == 0 && dark.g == 0 && dark.b == 0 && dark.a == 128);
  Color half = light_apply(c, 128);
  assert(half.r > 90 && half.r < 110);
}

/**
 * @brief Banding snaps to multiples of the band size
 *
 * @param none
 * @return none
 */
static void test_band(void) {
  assert(light_band(0, 16) == 0);
  assert(light_band(255, 16) == 240);
  assert(light_band(100, 1) == 100);
  assert(light_band(100, 300) == 100 && light_band(255, 256) == 255);
  assert(light_band(100, 16) >= light_band(90, 16));
}

/**
 * @brief Mixing interpolates levels
 *
 * @param none
 * @return none
 */
static void test_mix(void) {
  assert(light_mix(0, 200, 0.0f) == 0);
  assert(light_mix(0, 200, 1.0f) == 200);
  assert(light_mix(0, 200, 0.5f) == 100);
}

/**
 * @brief Points at different distances from one light get different levels
 *
 * @param none
 * @return none
 */
static void test_at(void) {
  Vector3 light = {3, 1.5f, 3};
  unsigned char near = light_at((Vector3){0, 1.5f, 3}, light, 255, 20.0f);
  unsigned char far = light_at((Vector3){12, 1.5f, 3}, light, 255, 20.0f);
  assert(near == 195 && far == 75);
  assert(light_band(near, 8) == 192 && light_band(far, 8) == 64);
}

int main(void) {
  test_attenuate(), test_at(), test_apply();
  test_band(), test_mix();
  return 0;
}
