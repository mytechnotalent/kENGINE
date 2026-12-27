/**
 * @file film_test.c
 * @brief Tests for the film-effect helpers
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

#include "film.h"
#include <assert.h>

/**
 * @brief The same inputs hash the same and neighbours differ
 *
 * @param none
 * @return none
 */
static void test_hash(void) {
  assert(grain_hash(3, 4, 5) == grain_hash(3, 4, 5));
  assert(grain_hash(3, 4, 5) != grain_hash(3, 4, 6));
  assert(grain_hash(3, 4, 5) != grain_hash(4, 4, 5));
  assert(grain_hash(3, 4, 5) != grain_hash(3, 5, 5));
}

/**
 * @brief Grain is signed and bounded
 *
 * @param none
 * @return none
 */
static void test_range(void) {
  for (int i = 0; i < 100; ++i) {
    float v = grain_value(i, i * 3, 1);
    assert(v >= -1.0f && v < 1.0f);
  }
}

/**
 * @brief Neighbouring coordinates give different grain
 *
 * @param none
 * @return none
 */
static void test_distinct(void) {
  int distinct = 0;
  for (int i = 0; i < 100; ++i)
    distinct += grain_value(i, i * 3, 1) != grain_value(i + 1, i * 3, 1);
  assert(distinct > 90);
}

/**
 * @brief The vignette is 1 at the center and optionable
 *
 * @param none
 * @return none
 */
static void test_vignette(void) {
  assert(vignette_at((Vector2){0.5f, 0.5f}, 1.0f) == 1.0f);
  assert(vignette_at((Vector2){0, 0}, 1.0f) < 0.7f);
  assert(vignette_at((Vector2){0, 0}, 0.0f) == 1.0f);
}

/**
 * @brief Zero amounts leave the color alone
 *
 * @param none
 * @return none
 */
static void test_identity(void) {
  Color c = {100, 150, 200, 255};
  Color out = film_apply(c, (Vector2){0.5f, 0.5f}, 0, 0.0f, 0.0f);
  assert(out.r == c.r && out.g == c.g && out.b == c.b);
}

/**
 * @brief Effects darken edges and keep alpha
 *
 * @param none
 * @return none
 */
static void test_effects(void) {
  Color c = {200, 200, 200, 128};
  Color corner = film_apply(c, (Vector2){0.01f, 0.01f}, 0, 0.0f, 2.0f);
  assert(corner.r < c.r && corner.a == 128);
  Color grained = film_apply(c, (Vector2){0.5f, 0.5f}, 1, 0.5f, 0.0f);
  assert(grained.a == 128);
}

int main(void) {
  test_hash(), test_range(), test_distinct(), test_vignette();
  test_identity(), test_effects();
  return 0;
}
