/**
 * @file wad.c
 * @brief Reads and writes WAD files
 * @author Kevin Thomas
 * @date December 26, 2026
 *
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

#include "wad.h"
#include <string.h>

void wad_put(uint8_t *at, int32_t value, int bytes) {
  for (int i = 0; i < bytes; ++i)
    at[i] = (uint8_t)((uint32_t)value >> (8 * i));
}

int32_t wad_get(const uint8_t *at, int bytes) {
  uint32_t value = 0;
  for (int i = 0; i < bytes; ++i)
    value |= (uint32_t)at[i] << (8 * i);
  return bytes == 2 ? (int16_t)value : (int32_t)value;
}

/**
 * @brief Offset behind the last lump, where the directory starts
 *
 * @param lumps lumps
 * @param count number of lumps
 * @return size of the header and the lumps
 */
static int lumps_end(const lump_t *lumps, int count) {
  int size = WAD_HEADER;
  for (int i = 0; i < count; ++i)
    size += lumps[i].size;
  return size;
}

/**
 * @brief Start a file with its header
 *
 * @param w file, replaced
 * @param count number of lumps
 * @param table offset of the directory
 * @return index of the first lump, 0
 */
static int put_header(wad_t *w, int count, int table) {
  memset(w, 0, sizeof(*w));
  memcpy(w->bytes, "PWAD", 4);
  wad_put(w->bytes + 4, count, 4);
  wad_put(w->bytes + 8, table, 4);
  w->size = table + count * WAD_ENTRY;
  return 0;
}

/**
 * @brief Write one lump and its entry in the directory
 *
 * @param w file
 * @param entry offset of the entry
 * @param at offset of the data
 * @param l lump
 * @return offset behind the data
 */
static int put_lump(wad_t *w, int entry, int at, const lump_t *l) {
  wad_put(w->bytes + entry, at, 4);
  wad_put(w->bytes + entry + 4, l->size, 4);
  memcpy(w->bytes + entry + 8, l->name, strnlen(l->name, WAD_NAME));
  memcpy(w->bytes + at, l->data, (size_t)l->size);
  return at + l->size;
}

bool wad_build(wad_t *w, const lump_t *lumps, int count) {
  int table = lumps_end(lumps, count), at = WAD_HEADER;
  if (table + count * WAD_ENTRY > WAD_MAX)
    return false;
  for (int i = put_header(w, count, table); i < count; ++i)
    at = put_lump(w, table + i * WAD_ENTRY, at, &lumps[i]);
  return at == table;
}

/**
 * @brief Whether a range of bytes lies inside the file
 *
 * @param w file
 * @param at first byte
 * @param size bytes
 * @return true when all of them exist
 */
static bool inside(const wad_t *w, int32_t at, int32_t size) {
  return at >= 0 && size >= 0 && at <= w->size && size <= w->size - at;
}

/**
 * @brief Whether the file starts with one of the two marks
 *
 * @param w file
 * @return true for IWAD and PWAD
 */
static bool marked(const wad_t *w) {
  return memcmp(w->bytes, "IWAD", 4) == 0 || memcmp(w->bytes, "PWAD", 4) == 0;
}

int wad_count(const wad_t *w) {
  if (!inside(w, 0, WAD_HEADER) || !marked(w))
    return -1;
  int32_t count = wad_get(w->bytes + 4, 4), table = wad_get(w->bytes + 8, 4);
  bool ok = count >= 0 && count <= WAD_MAX / WAD_ENTRY;
  return ok && inside(w, table, count * WAD_ENTRY) ? count : -1;
}

/**
 * @brief Offset of an entry of the directory
 *
 * @param w file with a good header
 * @param i index
 * @return offset in bytes
 */
static int entry_at(const wad_t *w, int i) {
  return wad_get(w->bytes + 8, 4) + i * WAD_ENTRY;
}

/**
 * @brief Read one entry of the directory
 *
 * @param w file
 * @param e first byte of the entry
 * @return lump, its data is NULL when it lies outside the file
 */
static lump_t read_entry(const wad_t *w, const uint8_t *e) {
  int32_t at = wad_get(e, 4), size = wad_get(e + 4, 4);
  lump_t l = {.data = inside(w, at, size) ? w->bytes + at : NULL, .size = size};
  memcpy(l.name, e + 8, WAD_NAME);
  return l;
}

bool wad_lump(const wad_t *w, int i, lump_t *out) {
  if (i < 0 || i >= wad_count(w))
    return false;
  *out = read_entry(w, w->bytes + entry_at(w, i));
  return out->data != NULL;
}

int wad_find(const wad_t *w, const char *name) {
  lump_t l;
  for (int i = wad_count(w) - 1; i >= 0; --i)
    if (wad_lump(w, i, &l) && strcmp(l.name, name) == 0)
      return i;
  return -1;
}
