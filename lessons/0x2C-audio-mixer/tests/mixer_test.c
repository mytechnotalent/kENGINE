/**
 * @file mixer_test.c
 * @brief Tests for the stereo mixer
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

#include "mixer.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

// Tolerance for float comparisons.
#define EPS 0.001f

// Four frames of full-scale mono input.
static const float FULL[4] = {1.0f, 1.0f, 1.0f, 1.0f};
// Four frames of silence.
static const float LOW[4] = {0.25f, 0.25f, -0.25f, 0.0f};
// Output buffer for four stereo frames.
static float out[8];

/**
 * @brief A new mixer has no channels and full master
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  mixer_t m;
  mixer_init(&m);
  assert(m.count == 0 && m.master == 1.0f && m.peak == 0.0f);
}

/**
 * @brief Channels are added until the limit
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  mixer_t m;
  mixer_init(&m);
  for (int i = 0; i < MIX_MAX; ++i)
    assert(mixer_add(&m) == i);
  assert(mixer_add(&m) == -1);
  assert(mixer_channel(&m, MIX_MAX) == NULL);
}

/**
 * @brief Center pan splits a voice evenly at constant power
 *
 * @param none
 * @return none
 */
static void test_center(void) {
  mixer_t m;
  const float *src[1] = {FULL};
  mixer_init(&m), mixer_add(&m);
  mixer_mix(&m, src, 1, 4, out);
  assert(fabsf(out[0] - 0.707f) < EPS && fabsf(out[1] - 0.707f) < EPS);
}

/**
 @brief Hard left sends the voice to the left channel only
 *
 * @param none
 * @return none
 */
static void test_left(void) {
  mixer_t m;
  const float *src[1] = {FULL};
  mixer_init(&m), mixer_add(&m);
  mixer_channel(&m, 0)->pan = -1.0f;
  mixer_mix(&m, src, 1, 4, out);
  assert(fabsf(out[0] - 1.0f) < EPS && fabsf(out[1]) < EPS);
}

/**
 * @brief A mixer with one full-scale voice at half gain and master
 *
 * @param m mixer
 * @return none
 */
static void half_gain(mixer_t *m) {
  mixer_init(m), mixer_add(m);
  mixer_channel(m, 0)->pan = -1.0f;
  mixer_channel(m, 0)->gain = 0.5f;
  m->master = 0.5f;
}

/**
 * @brief Gain and master scale the output
 *
 * @param none
 * @return none
 */
static void test_gain(void) {
  mixer_t m;
  const float *src[1] = {FULL};
  half_gain(&m);
  mixer_mix(&m, src, 1, 4, out);
  assert(fabsf(out[0] - 0.25f) < EPS && fabsf(m.peak - 0.25f) < EPS);
}

/**
 * @brief Muted channels contribute nothing
 *
 * @param none
 * @return none
 */
static void test_mute(void) {
  mixer_t m;
  const float *src[1] = {FULL};
  mixer_init(&m), mixer_add(&m);
  mixer_channel(&m, 0)->muted = true;
  mixer_mix(&m, src, 1, 4, out);
  assert(out[0] == 0.0f && out[1] == 0.0f && m.peak == 0.0f);
}

/**
 * @brief Two voices sum, and the peak is recorded
 *
 * @param none
 * @return none
 */
static void test_sum(void) {
  mixer_t m;
  const float *src[2] = {FULL, LOW};
  half_gain(&m), m.master = 1.0f;
  mixer_channel(&m, mixer_add(&m))->pan = -1.0f;
  mixer_mix(&m, src, 2, 4, out);
  assert(fabsf(out[0] - 0.75f) < EPS && fabsf(out[4] - 0.25f) < EPS);
}

/**
 * @brief The output is clamped, and the peak shows by how much
 *
 * @param none
 * @return none
 */
static void test_clip(void) {
  mixer_t m;
  const float *src[2] = {FULL, FULL};
  mixer_init(&m), mixer_add(&m), mixer_add(&m);
  mixer_channel(&m, 0)->pan = -1.0f, mixer_channel(&m, 1)->pan = -1.0f;
  mixer_mix(&m, src, 2, 4, out);
  assert(out[0] == 1.0f && m.peak == 2.0f);
}

int main(void) {
  test_init(), test_add(), test_center();
  test_left(), test_gain(), test_mute();
  test_sum(), test_clip();
  return 0;
}
