/**
 * @file save.c
 * @brief Save files: KENG header, tagged chunks and a CRC32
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
#include <stdint.h>
#include <stdio.h>

// "KENG" and "STAT" read as little-endian 32-bit values.
#define TAG_KENG 0x474E454Bu
#define TAG_STAT 0x54415453u
// CRC32 polynomial, reflected.
#define CRC_POLY 0xEDB88320u
// Longest path of the temporary file, with its ending.
#define PATH_SIZE 512

/**
 * @brief Byte writer over a fixed buffer
 */
typedef struct {
  unsigned char bytes[SAVE_SIZE]; // Encoded bytes.
  size_t used;                    // Bytes written.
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
 * @brief Write a value low byte first
 *
 * @param w writer
 * @param v value
 * @param count bytes to write, 2 or 4
 * @return none
 */
static void put(writer_t *w, uint32_t v, int count) {
  for (int i = 0; i < count; ++i)
    w->bytes[w->used++] = (unsigned char)(v >> (8 * i));
}

/**
 * @brief Read a value low byte first
 *
 * @param r reader
 * @param count bytes to read, 2 or 4
 * @return value, 0 after a short read
 */
static uint32_t get(reader_t *r, size_t count) {
  uint32_t v = 0;
  if (count > r->size - r->used)
    return r->ok = false, 0;
  for (size_t i = 0; i < count; ++i)
    v |= (uint32_t)r->bytes[r->used++] << (8 * i);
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
 * @brief Write the header: magic, version, flags and one chunk
 *
 * @param w writer
 * @return none
 */
static void put_header(writer_t *w) {
  put(w, TAG_KENG, 4);
  put(w, SAVE_VERSION, 2);
  put(w, 0, 2);
  put(w, 1, 4);
}

/**
 * @brief Write the STAT chunk
 *
 * @param w writer
 * @param s data
 * @return none
 */
static void put_stat(writer_t *w, const save_t *s) {
  put(w, TAG_STAT, 4);
  put(w, SAVE_STAT_SIZE, 4);
  put(w, (uint32_t)s->score, 4);
  put(w, (uint32_t)s->level, 4);
  put(w, (uint32_t)s->lives, 4);
}

/**
 * @brief Write every byte to a file and close it
 *
 * @param path file path
 * @param w encoded save
 * @return true when the write and the close both worked
 */
static bool write_all(const char *path, const writer_t *w) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  bool written = fwrite(w->bytes, 1, w->used, f) == w->used;
  return fclose(f) == 0 && written;
}

/**
 * @brief Move a finished file over the old one
 *
 * @param from finished file
 * @param to save path
 * @return true when it is in place
 */
static bool replace_file(const char *from, const char *to) {
#ifdef _WIN32
  remove(to);
#endif
  return rename(from, to) == 0;
}

/**
 * @brief Write to a temporary name, then rename
 *
 * @param path save path
 * @param w encoded save
 * @return true when the save is in place
 */
static bool write_safely(const char *path, const writer_t *w) {
  char tmp[PATH_SIZE];
  int n = snprintf(tmp, sizeof(tmp), "%s.tmp", path);
  if (n < 0 || n >= (int)sizeof(tmp))
    return false;
  return write_all(tmp, w) && replace_file(tmp, path);
}

bool save_write(const char *path, const save_t *s) {
  writer_t w = {0};
  put_header(&w);
  put_stat(&w, s);
  put(&w, crc32(w.bytes, w.used), 4);
  return write_safely(path, &w);
}

/**
 * @brief Read a whole file into a buffer
 *
 * @param path file path
 * @param buf destination of SAVE_MAX bytes
 * @return bytes read, 0 when the file cannot be opened
 */
static size_t read_all(const char *path, unsigned char *buf) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return 0;
  size_t n = fread(buf, 1, SAVE_MAX, f);
  fclose(f);
  return n;
}

/**
 * @brief Whether the last four bytes are the CRC of the rest
 *
 * @param buf file bytes
 * @param n file size, at least 4
 * @return true when they match
 */
static bool crc_ok(const unsigned char *buf, size_t n) {
  reader_t r = {buf, n, n - 4, true};
  return get(&r, 4) == crc32(buf, n - 4);
}

/**
 * @brief Read the payload of the STAT chunk
 *
 * @param r reader
 * @param size size field of the chunk
 * @param s receives the data
 * @return true when it is complete
 */
static bool read_stat(reader_t *r, uint32_t size, save_t *s) {
  if (size != SAVE_STAT_SIZE)
    return false;
  s->score = (int)get(r, 4);
  s->level = (int)get(r, 4);
  s->lives = (int)get(r, 4);
  return r->ok;
}

/**
 * @brief Step over a chunk this version does not know
 *
 * @param r reader
 * @param size size field of the chunk
 * @return true when the chunk fits in the file
 */
static bool skip(reader_t *r, uint32_t size) {
  if (size > r->size - r->used)
    return false;
  r->used += size;
  return true;
}

/**
 * @brief Read one chunk
 *
 * @param r reader
 * @param s receives the data
 * @param found set when it was STAT
 * @return false when the chunk is damaged
 */
static bool read_chunk(reader_t *r, save_t *s, bool *found) {
  uint32_t tag = get(r, 4);
  uint32_t size = get(r, 4);
  if (!r->ok || tag != TAG_STAT)
    return r->ok && skip(r, size);
  *found = read_stat(r, size, s);
  return *found;
}

/**
 * @brief Read every chunk
 *
 * @param r reader
 * @param count chunk count from the header
 * @param s receives the data
 * @return true when STAT was found and nothing is left over
 */
static bool read_chunks(reader_t *r, uint32_t count, save_t *s) {
  bool found = false;
  for (uint32_t i = 0; i < count; ++i)
    if (!read_chunk(r, s, &found))
      return false;
  return found && r->used == r->size;
}

/**
 * @brief Check the header and read the chunks
 *
 * @param r reader
 * @param s receives the data
 * @return true when the file is valid
 */
static bool parse(reader_t *r, save_t *s) {
  if (get(r, 4) != TAG_KENG || get(r, 2) != SAVE_VERSION)
    return false;
  get(r, 2);
  return read_chunks(r, get(r, 4), s);
}

/**
 * @brief Decode the bytes of a save file
 *
 * @param buf file bytes
 * @param n file size
 * @param s receives the data
 * @return true when the file is valid
 */
static bool decode(const unsigned char *buf, size_t n, save_t *s) {
  if (n < 4 || !crc_ok(buf, n))
    return false;
  reader_t r = {buf, n - 4, 0, true};
  return parse(&r, s);
}

bool save_read(const char *path, save_t *s) {
  unsigned char buf[SAVE_MAX];
  save_t tmp = {0};
  if (!decode(buf, read_all(path, buf), &tmp))
    return false;
  *s = tmp;
  return true;
}
