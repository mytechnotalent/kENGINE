/**
 * @file wav_test.c
 * @brief Tests for the WAV reader and writer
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

#include "wav.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

// Path used by every case.
#define PATH "build/t.wav"
// Buffer for the file-editing helpers.
#define TEST_MAX 4096
// Tolerance for float comparisons.
#define EPS 0.001f

/**
 * @brief Read a whole file
 *
 * @param buf destination
 * @param cap capacity
 * @return bytes read
 */
static int slurp(unsigned char *buf, int cap) {
  FILE *f = fopen(PATH, "rb");
  assert(f != NULL);
  int n = (int)fread(buf, 1, (size_t)cap, f);
  fclose(f);
  return n;
}

/**
 * @brief Write a whole file
 *
 * @param buf source
 * @param n bytes
 * @return none
 */
static void spit(const unsigned char *buf, int n) {
  FILE *f = fopen(PATH, "wb");
  assert(f != NULL);
  fwrite(buf, 1, (size_t)n, f);
  fclose(f);
}

/**
 * @brief Overwrite one byte of the test file
 *
 * @param at offset
 * @param x new byte
 * @return none
 */
static void patch(int at, unsigned char x) {
  unsigned char buf[TEST_MAX];
  int n = slurp(buf, sizeof(buf));
  buf[at] = x;
  spit(buf, n);
}

/**
 * @brief Halve the test file
 *
 * @param none
 * @return none
 */
static void truncate_file(void) {
  unsigned char buf[TEST_MAX];
  int n = slurp(buf, sizeof(buf));
  spit(buf, n / 2);
}

/**
 * @brief Written samples load back with the same values
 *
 * @param none
 * @return none
 */
static void test_roundtrip(void) {
  short s[4] = {0, 1000, -1000, 32767};
  wav_t w;
  assert(wav_write(PATH, s, 4, 44100));
  assert(wav_load(&w, PATH));
  assert(w.rate == 44100 && w.channels == 1 && w.bits == 16);
  wav_free(&w);
}

/**
 * @brief Sample values survive the round trip
 *
 * @param none
 * @return none
 */
static void test_roundtrip_values(void) {
  short s[4] = {0, 1000, -1000, 32767};
  wav_t w;
  wav_write(PATH, s, 4, 44100);
  wav_load(&w, PATH);
  assert(w.frames == 4 && fabsf(wav_sample(&w, 1) - 1000.0f / 32768.0f) < EPS);
  wav_free(&w);
}

/**
 * @brief A wrong magic number is rejected
 *
 * @param none
 * @return none
 */
static void test_magic(void) {
  short s[2] = {1, 2};
  wav_t w;
  wav_write(PATH, s, 2, 8000);
  patch(0, 'X');
  assert(!wav_load(&w, PATH));
}

/**
 * @brief A truncated file is rejected
 *
 * @param none
 * @return none
 */
static void test_truncated(void) {
  short s[2] = {1, 2};
  wav_t w;
  wav_write(PATH, s, 2, 8000);
  truncate_file();
  assert(!wav_load(&w, PATH));
}

/**
 * @brief Out-of-range frames read as silence
 *
 * @param none
 * @return none
 */
static void test_bounds(void) {
  short s[1] = {100};
  wav_t w;
  wav_write(PATH, s, 1, 8000);
  wav_load(&w, PATH);
  assert(wav_sample(&w, -1) == 0.0f && wav_sample(&w, 1) == 0.0f);
  wav_free(&w);
}

/**
 * @brief A missing file fails cleanly
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  wav_t w;
  assert(!wav_load(&w, "build/missing.wav"));
}

/**
 * @brief Write two samples, then cut the file to n bytes
 *
 * @param n bytes kept
 * @return none
 */
static void write_cut(int n) {
  short s[2] = {1, 2};
  unsigned char buf[TEST_MAX];
  assert(wav_write(PATH, s, 2, 8000));
  assert(slurp(buf, sizeof(buf)) == 48);
  spit(buf, n);
}

/**
 * @brief Every possible cut of a 48-byte file is rejected
 *
 * @param none
 * @return none
 */
static void test_every_cut(void) {
  wav_t w;
  for (int n = 0; n < 48; ++n) {
    write_cut(n);
    assert(!wav_load(&w, PATH));
  }
}

/**
 * @brief A data size of 0x7FFFFFFF is rejected, not trusted
 *
 * @param none
 * @return none
 */
static void test_huge_chunk(void) {
  wav_t w;
  write_cut(48);
  patch(40, 0xFF), patch(41, 0xFF), patch(42, 0xFF), patch(43, 0x7F);
  assert(!wav_load(&w, PATH));
}

int main(void) {
  test_roundtrip(), test_roundtrip_values();
  test_magic(), test_truncated(), test_bounds(), test_missing();
  test_every_cut(), test_huge_chunk();
  return 0;
}
