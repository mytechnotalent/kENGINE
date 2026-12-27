/**
 * @file synth_test.c
 * @brief Tests for PCM tone generation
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

#include "synth.h"
#include <assert.h>
#include <math.h>

// Samples used by the buffer tests (0.1 s).
#define TEST_SAMPLES 4410

/**
 * @brief A tone starts at zero and is audible
 *
 * @param none
 * @return none
 */
static void test_tone(void) {
  short buf[TEST_SAMPLES];
  synth_tone(buf, TEST_SAMPLES, 440.0f, 1.0f);
  assert(buf[0] == 0);
  assert(synth_peak(buf, TEST_SAMPLES) > 1000);
}

/**
 * @brief Decay makes the second half quieter than the first
 *
 * @param none
 * @return none
 */
static void test_decay(void) {
  short buf[TEST_SAMPLES];
  synth_tone(buf, TEST_SAMPLES, 220.0f, 0.05f);
  int first = synth_peak(buf, TEST_SAMPLES / 2);
  int second = synth_peak(buf + TEST_SAMPLES / 2, TEST_SAMPLES / 2);
  assert(second < first);
}

/**
 * @brief Peak is the largest absolute value
 *
 * @param none
 * @return none
 */
static void test_peak(void) {
  short buf[] = {0, -5, 3, -10, 8};
  assert(synth_peak(buf, 5) == 10);
}

/**
 * @brief An octave doubles the frequency
 *
 * @param none
 * @return none
 */
static void test_note(void) {
  assert(fabsf(synth_note(0) - 440.0f) < 0.01f);
  assert(fabsf(synth_note(12) - 880.0f) < 0.01f);
  assert(fabsf(synth_note(-12) - 220.0f) < 0.01f);
}

int main(void) {
  test_tone();
  test_decay();
  test_peak();
  test_note();
  return 0;
}
