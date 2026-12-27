/**
 * @file blend_test.c
 * @brief Tests for the blend modes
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

#include "blend.h"
#include <assert.h>

// An opaque destination.
static const Color DST = {60, 120, 200, 255};

/**
 * @brief Alpha honors the source alpha
 *
 * @param none
 * @return none
 */
static void test_alpha(void) {
  assert(blend_apply(MIX_ALPHA, (Color){255, 0, 0, 0}, DST).r == DST.r);
  Color full = blend_apply(MIX_ALPHA, (Color){255, 0, 0, 255}, DST);
  assert(full.r == 255 && full.g == 0);
  Color half = blend_apply(MIX_ALPHA, (Color){255, 0, 0, 128}, DST);
  assert(half.r > 140 && half.r < 170);
}

/**
 * @brief Add saturates and is order independent
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  Color s = {200, 60, 60, 160};
  Color a = blend_apply(MIX_ADD, s, DST);
  assert(a.r == 185 && a.g == 158 && a.b == 238);
  assert(blend_apply(MIX_ADD, WHITE, DST).r == 255);
}

/**
 * @brief Multiply has white as identity and black as zero
 *
 * @param none
 * @return none
 */
static void test_multiply(void) {
  Color w = blend_apply(MIX_MULTIPLY, WHITE, DST);
  assert(w.r == DST.r && w.g == DST.g && w.b == DST.b);
  Color k = blend_apply(MIX_MULTIPLY, BLACK, DST);
  assert(k.r == 0 && k.g == 0 && k.b == 0);
}

/**
 * @brief None leaves the destination and names are bounded
 *
 * @param none
 * @return none
 */
static void test_none(void) {
  Color c = blend_apply(MIX_NONE, RED, DST);
  assert(c.r == DST.r && c.g == DST.g);
  assert(blend_name(MIX_ADD)[0] == 'a');
  assert(blend_name((blend_mode_t)99)[0] == '?');
}

/**
 * @brief Additive layers give the same color in either order
 *
 * @param none
 * @return none
 */
static void test_add_order(void) {
  Color s = {200, 60, 60, 160}, u = {20, 10, 0, 255};
  Color one = blend_apply(MIX_ADD, u, blend_apply(MIX_ADD, s, DST));
  Color two = blend_apply(MIX_ADD, s, blend_apply(MIX_ADD, u, DST));
  assert(one.r == 205 && one.g == 168);
  assert(ColorIsEqual(one, two));
}

/**
 * @brief A premultiplied source darkens, a straight one can brighten
 *
 * @param none
 * @return none
 */
static void test_premultiplied(void) {
  Color s = {200, 60, 60, 160};
  Color p = blend_premultiply(s);
  assert(p.r == 125 && p.g == 38 && p.a == 160);
  assert(blend_apply(MIX_MULTIPLY, s, DST).r == 69);
  assert(blend_apply(MIX_MULTIPLY, p, DST).r == 51);
}

int main(void) {
  test_add_order(), test_premultiplied();
  test_alpha(), test_add();
  test_multiply(), test_none();
  return 0;
}
