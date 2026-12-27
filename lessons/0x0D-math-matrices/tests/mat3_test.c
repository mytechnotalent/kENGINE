/**
 * @file mat3_test.c
 * @brief Tests for the 3x3 transform matrices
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

#include "mat3.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.0001f

/**
 * @brief The identity changes nothing
 *
 * @param none
 * @return none
 */
static void test_identity(void) {
  Vector2 p = mat3_apply(mat3_identity(), (Vector2){3.0f, 4.0f});
  assert(p.x == 3.0f && p.y == 4.0f);
}

/**
 * @brief Translation adds its offsets
 *
 * @param none
 * @return none
 */
static void test_translate(void) {
  Vector2 p = mat3_apply(mat3_translate(10.0f, 20.0f), (Vector2){1.0f, 2.0f});
  assert(p.x == 11.0f && p.y == 22.0f);
}

/**
 * @brief Scaling multiplies each component
 *
 * @param none
 * @return none
 */
static void test_scale(void) {
  Vector2 p = mat3_apply(mat3_scale(2.0f, 3.0f), (Vector2){4.0f, 5.0f});
  assert(p.x == 8.0f && p.y == 15.0f);
}

/**
 * @brief A quarter turn sends x to y
 *
 * @param none
 * @return none
 */
static void test_rotate(void) {
  Vector2 p = mat3_apply(mat3_rotate(PI / 2.0f), (Vector2){1.0f, 0.0f});
  assert(fabsf(p.x) < EPS && fabsf(p.y - 1.0f) < EPS);
}

/**
 * @brief Order matters: T*S and S*T differ
 *
 * @param none
 * @return none
 */
static void test_order(void) {
  mat3_t t = mat3_translate(10.0f, 0.0f), s = mat3_scale(2.0f, 2.0f);
  Vector2 a = mat3_apply(mat3_mul(t, s), (Vector2){1.0f, 0.0f});
  Vector2 b = mat3_apply(mat3_mul(s, t), (Vector2){1.0f, 0.0f});
  assert(fabsf(a.x - 12.0f) < EPS);
  assert(fabsf(b.x - 22.0f) < EPS);
}

/**
 * @brief The origin maps to the translation column
 *
 * @param none
 * @return none
 */
static void test_origin(void) {
  mat3_t m = mat3_mul(mat3_translate(5.0f, 7.0f), mat3_rotate(1.0f));
  Vector2 p = mat3_apply(m, (Vector2){0.0f, 0.0f});
  assert(fabsf(p.x - 5.0f) < EPS && fabsf(p.y - 7.0f) < EPS);
}

int main(void) {
  test_identity(), test_translate(), test_scale();
  test_rotate(), test_order(), test_origin();
  return 0;
}
