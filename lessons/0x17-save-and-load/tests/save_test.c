/**
 * @file save_test.c
 * @brief Tests for the versioned save file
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

// Ask the C library for mkdir and rmdir on Linux too.
#define _POSIX_C_SOURCE 200809L

#include "save.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

// Path used by every case.
#define PATH "build/t.sav"
// Size of a version-1 save: 4 magic + 2 version + 2 flags + 4 chunks
// + 4 tag + 4 size + 16 payload + 4 crc.
#define SAVE_SIZE 40

/**
 * @brief Read a whole file
 *
 * @param path file path
 * @param buf destination
 * @param cap capacity
 * @return bytes read
 */
static int slurp(const char *path, unsigned char *buf, int cap) {
  FILE *f = fopen(path, "rb");
  assert(f != NULL);
  int n = (int)fread(buf, 1, (size_t)cap, f);
  fclose(f);
  return n;
}

/**
 * @brief Write a whole file
 *
 * @param path file path
 * @param buf source
 * @param n bytes
 * @return none
 */
static void spit(const char *path, const unsigned char *buf, int n) {
  FILE *f = fopen(path, "wb");
  assert(f != NULL);
  fwrite(buf, 1, (size_t)n, f);
  fclose(f);
}

/**
 * @brief Overwrite one byte of a file
 *
 * @param path file path
 * @param at offset
 * @param x new byte
 * @return none
 */
static void patch(const char *path, int at, unsigned char x) {
  unsigned char buf[SAVE_MAX];
  int n = slurp(path, buf, sizeof(buf));
  buf[at] = x;
  spit(path, buf, n);
}

/**
 * @brief Halve a file's length
 *
 * @param path file path
 * @return none
 */
static void truncate_file(const char *path) {
  unsigned char buf[SAVE_MAX];
  int n = slurp(path, buf, sizeof(buf));
  spit(path, buf, n / 2);
}

/**
 * @brief CRC32 of a buffer, written independently of save.c
 *
 * @param p bytes
 * @param n count
 * @return checksum
 */
static uint32_t crc_of(const unsigned char *p, int n) {
  uint32_t crc = 0xFFFFFFFFu;
  for (int i = 0; i < n * 8; ++i) {
    uint32_t bit = (crc ^ (uint32_t)(p[i / 8] >> (i % 8))) & 1u;
    crc = (crc >> 1) ^ (bit ? 0xEDB88320u : 0u);
  }
  return ~crc;
}

/**
 * @brief Append the correct checksum to some bytes
 *
 * @param buf bytes, with room for 4 more
 * @param n count
 * @return none
 */
static void seal(unsigned char *buf, int n) {
  uint32_t crc = crc_of(buf, n);
  for (int i = 0; i < 4; ++i)
    buf[n + i] = (unsigned char)(crc >> (8 * i));
}

/**
 * @brief Cut a file, change one byte and give it a correct checksum
 *
 * @param path file path
 * @param n bytes to keep before the checksum
 * @param at offset
 * @param x new byte
 * @return none
 */
static void forge(const char *path, int n, int at, unsigned char x) {
  unsigned char buf[SAVE_MAX] = {0};
  slurp(path, buf, sizeof(buf));
  buf[at] = x;
  seal(buf, n);
  spit(path, buf, n + 4);
}

/**
 * @brief Forge a good save and check that it is refused without side effects
 *
 * @param n bytes to keep before the checksum
 * @param at offset
 * @param x new byte
 * @return none
 */
static void check_forged(int n, int at, unsigned char x) {
  save_data_t d = {{1, 2}, 3, 4}, r = {{9, 9}, 9, 9};
  assert(save_write(PATH, &d));
  forge(PATH, n, at, x);
  assert(!save_read(PATH, &r));
  assert(r.pos.x == 9 && r.pos.y == 9 && r.score == 9 && r.level == 9);
}

/**
 * @brief What is written is read back
 *
 * @param none
 * @return none
 */
static void test_roundtrip(void) {
  save_data_t out = {{123.0f, 456.0f}, 7, 2}, in = {0};
  assert(save_write(PATH, &out));
  assert(save_read(PATH, &in));
  assert(in.pos.x == 123.0f && in.pos.y == 456.0f);
  assert(in.score == 7 && in.level == 2);
}

/**
 * @brief A wrong magic number is rejected
 *
 * @param none
 * @return none
 */
static void test_magic(void) {
  save_data_t d = {{1, 2}, 3, 4}, r;
  assert(save_write(PATH, &d));
  patch(PATH, 0, 'X');
  assert(!save_read(PATH, &r));
}

/**
 * @brief A wrong checksum is rejected
 *
 * @param none
 * @return none
 */
static void test_crc(void) {
  save_data_t d = {{1, 2}, 3, 4}, r;
  assert(save_write(PATH, &d));
  patch(PATH, SAVE_SIZE - 1, 0);
  assert(!save_read(PATH, &r));
}

/**
 * @brief A truncated file is rejected
 *
 * @param none
 * @return none
 */
static void test_truncate(void) {
  save_data_t d = {{1, 2}, 3, 4}, r;
  assert(save_write(PATH, &d));
  truncate_file(PATH);
  assert(!save_read(PATH, &r));
}

/**
 * @brief A missing file is rejected
 *
 * @param none
 * @return none
 */
static void test_missing(void) {
  save_data_t r;
  assert(!save_read("build/missing.sav", &r));
}

/**
 * @brief Header and chunk fields are checked even when the checksum is right
 *
 * @param none
 * @return none
 */
static void test_forged_fields(void) {
  check_forged(36, 0, 'X');
  check_forged(36, 4, 2);
  check_forged(36, 8, 2);
  check_forged(36, 12, 'X');
  check_forged(36, 16, 15);
}

/**
 * @brief A file that ends inside the payload is refused
 *
 * @param none
 * @return none
 */
static void test_short_payload(void) {
  for (int n = 1; n < 36; ++n)
    check_forged(n, 0, 'K');
}

/**
 * @brief Values the game cannot use are refused
 *
 * @param none
 * @return none
 */
static void test_forged_values(void) {
  check_forged(36, 23, 0x7F), check_forged(36, 31, 0xFF);
  check_forged(36, 32, 0), check_forged(36, 35, 0x80);
}

/**
 * @brief Extra bytes after the chunk are refused
 *
 * @param none
 * @return none
 */
static void test_trailing(void) { check_forged(40, 36, 0); }

/**
 * @brief A failed save leaves the old file as it was
 *
 * @param none
 * @return none
 */
static void test_failed_write(void) {
  save_data_t a = {{1, 2}, 3, 4}, b = {{5, 6}, 7, 8}, r;
  assert(save_write(PATH, &a));
  assert(mkdir(PATH ".tmp", 0755) == 0);
  assert(!save_write(PATH, &b));
  rmdir(PATH ".tmp");
  assert(save_read(PATH, &r) && r.score == 3);
}

int main(void) {
  test_roundtrip(), test_magic(), test_crc();
  test_truncate(), test_missing(), test_forged_fields();
  test_short_payload(), test_forged_values(), test_trailing();
  test_failed_write();
  return 0;
}
