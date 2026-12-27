/**
 * @file save_test.c
 * @brief Tests for the KENG save file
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

#include "save.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Path used by every case.
#define PATH "build/t.sav"

// Score 1250, level 3 and 2 lives, byte by byte.
static const unsigned char GOLDEN[SAVE_SIZE] = {
    0x4B, 0x45, 0x4E, 0x47, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x53, 0x54, 0x41, 0x54, 0x0C, 0x00, 0x00, 0x00, 0xE2, 0x04, 0x00, 0x00,
    0x03, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x36, 0xDF, 0x10, 0xE7};
// The same save with an unknown 3-byte WRLD chunk in front of STAT.
static const unsigned char EXTRA[] = {
    0x4B, 0x45, 0x4E, 0x47, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x57, 0x52, 0x4C, 0x44, 0x03, 0x00, 0x00, 0x00, 0x07, 0x07, 0x07, 0x53,
    0x54, 0x41, 0x54, 0x0C, 0x00, 0x00, 0x00, 0xE2, 0x04, 0x00, 0x00, 0x03,
    0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x9C, 0x61, 0x59, 0x72};

/**
 * @brief Write a whole file
 *
 * @param buf source
 * @param n bytes
 * @return none
 */
static void spit(const unsigned char *buf, size_t n) {
  FILE *f = fopen(PATH, "wb");
  assert(f != NULL && fwrite(buf, 1, n, f) == n);
  fclose(f);
}

/**
 * @brief Whether a file is refused and the caller's data stays as it was
 *
 * @param path file path
 * @return true when both hold
 */
static bool refused(const char *path) {
  save_t s = {500, 2, 1};
  bool ok = save_read(path, &s);
  return !ok && s.score == 500 && s.level == 2 && s.lives == 1;
}

/**
 * @brief The file holds exactly the documented bytes
 *
 * @param none
 * @return none
 */
static void test_golden(void) {
  unsigned char buf[SAVE_MAX];
  save_t s = {1250, 3, 2};
  assert(save_write(PATH, &s));
  FILE *f = fopen(PATH, "rb");
  assert(f != NULL && fread(buf, 1, SAVE_MAX, f) == SAVE_SIZE);
  fclose(f), assert(memcmp(buf, GOLDEN, SAVE_SIZE) == 0);
}

/**
 * @brief What is written is read back, negative numbers included
 *
 * @param none
 * @return none
 */
static void test_round(void) {
  save_t a = {-7, 3, 2}, b = {0, 0, 0};
  assert(save_write(PATH, &a) && save_read(PATH, &b));
  assert(b.score == -7 && b.level == 3 && b.lives == 2);
}

/**
 * @brief Every shorter file is refused and changes nothing
 *
 * @param none
 * @return none
 */
static void test_truncated(void) {
  for (size_t n = 0; n < SAVE_SIZE; ++n)
    spit(GOLDEN, n), assert(refused(PATH));
}

/**
 * @brief Flipping any single bit is caught
 *
 * @param none
 * @return none
 */
static void test_flipped(void) {
  unsigned char buf[SAVE_SIZE];
  for (int bit = 0; bit < SAVE_SIZE * 8; ++bit) {
    memcpy(buf, GOLDEN, SAVE_SIZE);
    buf[bit / 8] ^= (unsigned char)(1 << (bit % 8));
    spit(buf, SAVE_SIZE), assert(refused(PATH));
  }
}

/**
 * @brief A raw struct dump and a missing file are refused
 *
 * @param none
 * @return none
 */
static void test_foreign(void) {
  int raw[3] = {500, 2, 1};
  spit((const unsigned char *)raw, sizeof(raw));
  assert(refused(PATH) && refused("build/nothing.sav"));
}

/**
 * @brief A chunk with an unknown tag is skipped
 *
 * @param none
 * @return none
 */
static void test_unknown_chunk(void) {
  save_t s = {0, 0, 0};
  spit(EXTRA, sizeof(EXTRA));
  assert(save_read(PATH, &s));
  assert(s.score == 1250 && s.level == 3 && s.lives == 2);
}

/**
 * @brief A save that cannot be written is reported
 *
 * @param none
 * @return none
 */
static void test_no_folder(void) {
  save_t s = {1250, 3, 2};
  assert(!save_write("build/no/such/folder/t.sav", &s));
}

int main(void) {
  test_golden(), test_round(), test_truncated(), test_flipped();
  test_foreign(), test_unknown_chunk(), test_no_folder();
  return 0;
}
