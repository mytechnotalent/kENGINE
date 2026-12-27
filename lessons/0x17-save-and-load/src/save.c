/**
 * @file save.c
 * @brief The versioned save file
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

#include "save.h"
#include "raylib.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// "KENG" and "PLYR" read as little-endian 32-bit values.
#define TAG_KENG 0x474E454Bu
#define TAG_PLYR 0x52594C50u
// Longest path of the temporary file, terminator included.
#define SAVE_TMP 512
// CRC32 polynomial, reflected.
#define CRC_POLY 0xEDB88320u

/**
 * @brief Byte writer over a fixed buffer
 */
typedef struct {
  unsigned char bytes[SAVE_MAX]; // Encoded bytes.
  size_t used;                   // Bytes written.
} writer_t;

/**
 * @brief Bounds-checked byte reader
 */
typedef struct {
  const unsigned char *bytes; // Input.
  size_t size;                // Bytes available.
  size_t used;                // Bytes read.
  bool ok;                    // False after a short read.
} reader_t;

/**
 * @brief Write a 16-bit value, low byte first
 *
 * @param w writer
 * @param v value
 * @return none
 */
static void put_u16(writer_t *w, uint16_t v) {
  for (int i = 0; i < 2; ++i)
    w->bytes[w->used++] = (unsigned char)(v >> (8 * i));
}

/**
 * @brief Write a 32-bit value, low byte first
 *
 * @param w writer
 * @param v value
 * @return none
 */
static void put_u32(writer_t *w, uint32_t v) {
  for (int i = 0; i < 4; ++i)
    w->bytes[w->used++] = (unsigned char)(v >> (8 * i));
}

/**
 * @brief Write a float as its 32-bit pattern
 *
 * @param w writer
 * @param v value
 * @return none
 */
static void put_f32(writer_t *w, float v) {
  uint32_t bits;
  memcpy(&bits, &v, sizeof(bits));
  put_u32(w, bits);
}

/**
 * @brief Write a four-character tag
 *
 * @param w writer
 * @param id tag
 * @return none
 */
static void put_tag(writer_t *w, const char *id) {
  for (int i = 0; i < 4; ++i)
    w->bytes[w->used++] = (unsigned char)id[i];
}

/**
 * @brief Write the file header
 *
 * @param w writer
 * @return none
 */
static void put_header(writer_t *w) {
  put_tag(w, "KENG");
  put_u16(w, SAVE_VERSION);
  put_u16(w, 0);
  put_u32(w, 1);
}

/**
 * @brief Write the player chunk
 *
 * @param w writer
 * @param d data
 * @return none
 */
static void put_player(writer_t *w, const save_data_t *d) {
  put_tag(w, "PLYR");
  put_u32(w, 16);
  put_f32(w, d->pos.x), put_f32(w, d->pos.y);
  put_u32(w, (uint32_t)d->score);
  put_u32(w, (uint32_t)d->level);
}

/**
 * @brief Read a 16-bit value
 *
 * @param r reader
 * @return value, 0 after a short read
 */
static uint16_t get_u16(reader_t *r) {
  if (r->used + 2 > r->size)
    return r->ok = false, 0;
  uint16_t v = 0;
  for (int i = 0; i < 2; ++i)
    v |= (uint16_t)r->bytes[r->used++] << (8 * i);
  return v;
}

/**
 * @brief Read a 32-bit value
 *
 * @param r reader
 * @return value, 0 after a short read
 */
static uint32_t get_u32(reader_t *r) {
  if (r->used + 4 > r->size)
    return r->ok = false, 0;
  uint32_t v = 0;
  for (int i = 0; i < 4; ++i)
    v |= (uint32_t)r->bytes[r->used++] << (8 * i);
  return v;
}

/**
 * @brief Read a float from its 32-bit pattern
 *
 * @param r reader
 * @return value
 */
static float get_f32(reader_t *r) {
  uint32_t bits = get_u32(r);
  float v;
  memcpy(&v, &bits, sizeof(v));
  return v;
}

/**
 * @brief Fold one byte into a CRC32
 *
 * @param crc running value
 * @param b byte
 * @return new value
 */
static uint32_t crc_byte(uint32_t crc, unsigned char b) {
  crc ^= b;
  for (int k = 0; k < 8; ++k)
    crc = (crc >> 1) ^ (CRC_POLY & (0u - (crc & 1u)));
  return crc;
}

/**
 * @brief CRC32 of a buffer
 *
 * @param p bytes
 * @param n count
 * @return checksum
 */
static uint32_t crc32(const unsigned char *p, size_t n) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < n; ++i)
    crc = crc_byte(crc, p[i]);
  return ~crc;
}

/**
 * @brief Whether the trailing checksum matches the data
 *
 * @param buf file bytes
 * @param n file size
 * @return true when valid
 */
static bool crc_ok(const unsigned char *buf, size_t n) {
  reader_t r = {buf, n, n - 4, true};
  uint32_t stored = get_u32(&r);
  return stored == crc32(buf, n - 4);
}

/**
 * @brief Read a whole file into a buffer
 *
 * @param path file path
 * @param buf destination
 * @param cap buffer capacity
 * @return bytes read, or -1
 */
static int file_read_all(const char *path, unsigned char *buf, size_t cap) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return -1;
  size_t n = fread(buf, 1, cap, f);
  fclose(f);
  return (int)n;
}

/**
 * @brief Write bytes to a file
 *
 * @param path file path
 * @param p bytes
 * @param n count
 * @return true on success
 */
static bool file_write_all(const char *path, const unsigned char *p, size_t n) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  bool ok = fwrite(p, 1, n, f) == n;
  return fclose(f) == 0 && ok;
}

/**
 * @brief Write a temporary file, then put it in the place of the old one
 *
 * @param path file path
 * @param p bytes
 * @param n count
 * @return true on success, false with the old file untouched
 */
static bool file_replace(const char *path, const unsigned char *p, size_t n) {
  char tmp[SAVE_TMP];
  if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= SAVE_TMP)
    return false;
  if (!file_write_all(tmp, p, n))
    return remove(tmp), false;
  return rename(tmp, path) == 0;
}

/**
 * @brief Read and check the file header
 *
 * @param r reader
 * @return true when magic, version and chunk count match
 */
static bool read_header(reader_t *r) {
  if (get_u32(r) != TAG_KENG || get_u16(r) != SAVE_VERSION)
    return false;
  get_u16(r);
  return get_u32(r) == 1;
}

/**
 * @brief Read the player chunk
 *
 * @param r reader
 * @param d receives the data
 * @return true when the chunk is complete
 */
static bool read_player(reader_t *r, save_data_t *d) {
  if (get_u32(r) != TAG_PLYR || get_u32(r) != 16)
    return false;
  d->pos.x = get_f32(r), d->pos.y = get_f32(r);
  d->score = (int)get_u32(r);
  d->level = (int)get_u32(r);
  return r->ok;
}

/**
 * @brief Whether loaded values make sense for the game
 *
 * @param d data
 * @return true when the position is finite and the counters are in range
 */
static bool data_ok(const save_data_t *d) {
  return isfinite(d->pos.x) && isfinite(d->pos.y) && d->score >= 0 &&
         d->level >= 1;
}

/**
 * @brief Decode a whole save, storing it only when every check passes
 *
 * @param r reader over the bytes before the checksum
 * @param d receives the data, untouched on failure
 * @return true when valid
 */
static bool parse(reader_t *r, save_data_t *d) {
  save_data_t got;
  bool ok = read_header(r) && read_player(r, &got);
  if (!ok || r->used != r->size || !data_ok(&got))
    return false;
  *d = got;
  return true;
}

bool save_write(const char *path, const save_data_t *d) {
  writer_t w = {0};
  put_header(&w);
  put_player(&w, d);
  put_u32(&w, crc32(w.bytes, w.used));
  return file_replace(path, w.bytes, w.used);
}

bool save_read(const char *path, save_data_t *d) {
  unsigned char buf[SAVE_MAX];
  int n = file_read_all(path, buf, sizeof(buf));
  if (n < 4 || !crc_ok(buf, (size_t)n))
    return false;
  reader_t r = {buf, (size_t)n - 4, 0, true};
  return parse(&r, d);
}
