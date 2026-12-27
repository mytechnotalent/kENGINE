/**
 * @file padmap_test.c
 * @brief Tests for action mapping across devices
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

#include "padmap.h"
#include <assert.h>
#include <math.h>

// Tolerance for float comparisons.
#define EPS 0.001f
// Dead zone used by every case.
#define DEAD 0.25f

/**
 * @brief Key values are clamped and bounded
 *
 * @param none
 * @return none
 */
static void test_key(void) {
  raw_t r = {0};
  binding_t b = {0, SRC_KEY, 1};
  r.keys[1] = 0.6f;
  assert(fabsf(binding_value(&b, &r, DEAD) - 0.6f) < EPS);
}

/**
 * @brief Key values clamp and missing keys read zero
 *
 * @param none
 * @return none
 */
static void test_key_clamps(void) {
  raw_t r = {0};
  binding_t b = {0, SRC_KEY, 1};
  r.keys[1] = -3.0f;
  assert(binding_value(&b, &r, DEAD) == -1.0f);
  b.key = 9;
  assert(binding_value(&b, &r, DEAD) == 0.0f);
}

/**
 * @brief Triggers clamp to 0..1
 *
 * @param none
 * @return none
 */
static void test_trigger(void) {
  raw_t r = {0};
  binding_t b = {2, SRC_TRIGGER, 0};
  r.trigger = 1.7f;
  assert(binding_value(&b, &r, DEAD) == 1.0f);
  r.trigger = -1.0f;
  assert(binding_value(&b, &r, DEAD) == 0.0f);
}

/**
 * @brief A trigger pressed half way gives a half, one a quarter in gives a
 * quarter
 *
 * @param none
 * @return none
 */
static void test_trigger_range(void) {
  raw_t r = {0};
  binding_t b = {2, SRC_TRIGGER, 0};
  r.trigger = 0.0f;
  assert(fabsf(binding_value(&b, &r, DEAD) - 0.5f) < EPS);
  r.trigger = -0.5f;
  assert(fabsf(binding_value(&b, &r, DEAD) - 0.25f) < EPS);
}

/**
 * @brief Sticks pass through the dead zone and rescale
 *
 * @param none
 * @return none
 */
static void test_stick(void) {
  raw_t r = {0};
  binding_t b = {0, SRC_STICK_X, 0};
  r.stick = (Vector2){0.1f, 0.0f};
  assert(binding_value(&b, &r, DEAD) == 0.0f);
  r.stick = (Vector2){1.0f, 0.0f};
  assert(fabsf(binding_value(&b, &r, DEAD) - 1.0f) < EPS);
}

/**
 * @brief Merging keeps the larger magnitude and its sign
 *
 * @param none
 * @return none
 */
static void test_merge(void) {
  assert(pad_merge(0.4f, -0.8f) == -0.8f);
  assert(pad_merge(-0.5f, 0.5f) == -0.5f);
  assert(pad_merge(0.0f, 0.2f) == 0.2f);
}

/**
 * @brief Duplicate bindings merge and bad actions are ignored
 *
 * @param none
 * @return none
 */
/**
 * @brief Merge bindings and raw input once
 *
 * @param out receives the mapped actions
 * @return none
 */
static void merge_once(mapped_t *out) {
  raw_t r = {0};
  binding_t binds[] = {{0, SRC_KEY, 0}, {0, SRC_STICK_X, 0}, {9, SRC_KEY, 0}};
  r.keys[0] = 0.4f, r.stick = (Vector2){0.9f, 0.0f};
  map_actions(out, binds, 3, &r, DEAD);
}

/**
 * @brief Duplicate bindings merge and bad actions are ignored
 *
 * @param none
 * @return none
 */
static void test_actions(void) {
  mapped_t out;
  merge_once(&out);
  assert(fabsf(out.value[0] - 0.8667f) < 0.01f);
  assert(out.value[1] == 0.0f);
}

int main(void) {
  test_key(), test_key_clamps(), test_trigger(), test_trigger_range();
  test_stick(), test_merge(), test_actions();
  return 0;
}
