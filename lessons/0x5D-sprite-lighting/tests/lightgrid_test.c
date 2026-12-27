/**
 * @file lightgrid_test.c
 * @brief Tests for the light grid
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
 * FROM, CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */

#include "lightgrid.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f

// 3x2 test grid.
static const unsigned char LEVELS[] = {0, 100, 200, 50, 150, 250};
// Grid over it.
static const lightgrid_t GRID = {3, 2, LEVELS};

/**
 * @brief Cell reads clamp at the edges
 *
 * @param none
 * @return none
 */
static void test_cell(void) {
  assert(light_cell(&GRID, 1, 0) == 100);
  assert(light_cell(&GRID, -1, -1) == 0);
  assert(light_cell(&GRID, 9, 9) == 250);
}

/**
 * @brief At cell centers the interpolated value is the cell
 *
 * @param none
 * @return none
 */
static void test_centers(void) {
  for (int y = 0; y < 2; ++y)
    for (int x = 0; x < 3; ++x)
      assert(fabsf(light_bilinear(&GRID, (Vector2){x + 0.5f, y + 0.5f}) -
                   (float)LEVELS[y * 3 + x]) < EPS);
}

/**
 * @brief Between two cells the value is the average
 *
 * @param none
 * @return none
 */
static void test_between(void) {
  float mid = light_bilinear(&GRID, (Vector2){1.0f, 0.5f});
  assert(fabsf(mid - 50.0f) < EPS);
}

/**
 * @brief Four corners blend bilinearly
 *
 * @param none
 * @return none
 */
static void test_blend(void) {
  float c = light_bilinear(&GRID, (Vector2){1.0f, 1.0f});
  assert(fabsf(c - 75.0f) < EPS);
}

/**
 * @brief Positions outside the grid clamp to the edges
 *
 * @param none
 * @return none
 */
static void test_clamp(void) {
  assert(fabsf(light_bilinear(&GRID, (Vector2){-5, -5})) < EPS);
  assert(fabsf(light_bilinear(&GRID, (Vector2){99, 99}) - 250.0f) < EPS);
}

/**
 * @brief Tint scales channels, keeping alpha
 *
 * @param none
 * @return none
 */
static void test_tint(void) {
  Color base = {200, 100, 50, 128};
  assert(light_tint(base, 255.0f).r == 200);
  assert(light_tint(base, 0.0f).r == 0 && light_tint(base, 0.0f).a == 128);
  assert(light_tint(base, 128.0f).r > 90 && light_tint(base, 128.0f).r < 110);
}

int main(void) {
  test_cell(), test_centers();
  test_between(), test_blend();
  test_clamp(), test_tint();
  return 0;
}
