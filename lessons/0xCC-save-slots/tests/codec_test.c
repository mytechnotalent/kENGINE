/**
 * @file codec_test.c
 * @brief Tests for bytes, limits and the checksum
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "codec.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief A small record for the tests
 */
typedef struct {
  int i;   // Number.
  float f; // Number with a fraction.
  bool b;  // Flag.
} thing_t;

// Bytes under test.
static uint8_t bytes[16];

/**
 * @brief Start at the first byte
 *
 * @param size bytes that may be used
 * @param writing direction
 * @return codec
 */
static codec_t start(size_t size, bool writing) {
  return (codec_t){bytes, size, 0, writing, true};
}

/**
 * @brief The lowest byte comes first
 *
 * @param none
 * @return none
 */
static void test_order(void) {
  codec_t c = start(16, true);
  uint32_t big = 0x12345678u;
  uint16_t small = 0x0102u;
  codec_u32(&c, &big), codec_u16(&c, &small);
  assert(c.ok && c.pos == 6);
  assert(memcmp(bytes, "\x78\x56\x34\x12\x02\x01", 6) == 0);
}

/**
 * @brief The bytes of -2 and 1.0
 *
 * @param none
 * @return none
 */
static void test_signed(void) {
  codec_t c = start(16, true);
  int minus = -2;
  float one = 1.0f;
  codec_int(&c, &minus), codec_float(&c, &one);
  assert(memcmp(bytes, "\xFE\xFF\xFF\xFF\x00\x00\x80\x3F", 8) == 0);
}

/**
 * @brief Describe a record once, for both directions
 *
 * @param c codec
 * @param t record
 * @return none
 */
static void transfer(codec_t *c, thing_t *t) {
  codec_int(c, &t->i), codec_float(c, &t->f), codec_bool(c, &t->b);
}

/**
 * @brief What was written comes back
 *
 * @param none
 * @return none
 */
static void test_back(void) {
  codec_t w = start(16, true), r = start(16, false);
  thing_t out = {-123456, -0.1f, true}, in = {0};
  transfer(&w, &out), transfer(&r, &in);
  assert(w.ok && r.ok && w.pos == 9 && r.pos == 9);
  assert(in.i == out.i && in.f == out.f && in.b == out.b);
}

/**
 * @brief A number that does not fit stops the codec for good
 *
 * @param none
 * @return none
 */
static void test_end(void) {
  uint32_t v = 7;
  uint16_t w = 7;
  codec_t c = start(6, true);
  codec_u32(&c, &v), assert(c.ok);
  codec_u32(&c, &v), assert(!c.ok && c.pos == 4);
  codec_u16(&c, &w), assert(!c.ok && c.pos == 4);
}

/**
 * @brief A flag of 2 and a number that is not finite are refused
 *
 * @param none
 * @return none
 */
static void test_impossible(void) {
  bool b = false;
  float f = NAN;
  bytes[0] = 2;
  codec_t c = start(16, false);
  codec_bool(&c, &b), assert(!c.ok);
  c = start(16, true), codec_float(&c, &f), assert(!c.ok);
}

/**
 * @brief The known check value, one letter, nothing, and two swapped bytes
 *
 * @param none
 * @return none
 */
static void test_crc(void) {
  assert(codec_crc((const uint8_t *)"123456789", 9) == 0xCBF43926u);
  assert(codec_crc((const uint8_t *)"A", 1) == 0xD3D99E8Bu);
  assert(codec_crc((const uint8_t *)"", 0) == 0u);
  assert(codec_crc((const uint8_t *)"AB", 2) !=
         codec_crc((const uint8_t *)"BA", 2));
}

int main(void) {
  test_order(), test_signed(), test_back();
  test_end(), test_impossible(), test_crc();
  printf("codec: byte order, limits, CRC-32 check value CBF43926: ok\n");
  return 0;
}
