/**
 * @file hmap.c
 * @brief The string-to-int hash map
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

#include "hmap.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// FNV-1a 32-bit offset basis and prime.
#define FNV_OFFSET 2166136261u
#define FNV_PRIME 16777619u

/**
 * @brief FNV-1a hash of a string
 *
 * @param key key
 * @return 32-bit hash
 */
static uint32_t hash_key(const char *key) {
  uint32_t h = FNV_OFFSET;
  for (const unsigned char *p = (const unsigned char *)key; *p; ++p)
    h = (h ^ *p) * FNV_PRIME;
  return h;
}

/**
 * @brief Slot holding a key, or the first free slot on its probe path
 *
 * @param m map
 * @param key key
 * @return slot index
 */
static int find_slot(const hmap_t *m, const char *key) {
  int i = (int)(hash_key(key) % (uint32_t)m->capacity);
  while (m->entries[i].key[0] != '\0' && strcmp(m->entries[i].key, key) != 0)
    i = (i + 1) % m->capacity;
  return i;
}

/**
 * @brief Write a key and value into a slot, counting a new key
 *
 * @param m map
 * @param i slot index
 * @param key key
 * @param value value
 * @return none
 */
static void entry_put(hmap_t *m, int i, const char *key, int value) {
  if (m->entries[i].key[0] == '\0')
    ++m->count;
  snprintf(m->entries[i].key, HMAP_KEY, "%s", key);
  m->entries[i].value = value;
}

/**
 * @brief Reinsert every old entry into the resized map
 *
 * @param m map
 * @param old old slots
 * @param old_cap old capacity
 * @return none
 */
static void rebucket(hmap_t *m, hmap_entry_t *old, int old_cap) {
  for (int i = 0; i < old_cap; ++i)
    if (old[i].key[0] != '\0')
      hmap_set(m, old[i].key, old[i].value);
}

/**
 * @brief Allocate a new slot array and rehash into it
 *
 * @param m map
 * @param old old slots
 * @param old_cap old capacity
 * @param cap new capacity
 * @return true on success
 */
static bool hmap_rebuild(hmap_t *m, hmap_entry_t *old, int old_cap, int cap) {
  hmap_entry_t *fresh = calloc((size_t)cap, sizeof(hmap_entry_t));
  if (fresh == NULL)
    return false;
  m->entries = fresh, m->capacity = cap, m->count = 0;
  rebucket(m, old, old_cap);
  return true;
}

/**
 * @brief Double the capacity or make the first allocation
 *
 * @param m map
 * @return true on success
 */
static bool hmap_grow(hmap_t *m) {
  int cap = m->capacity ? m->capacity * 2 : HMAP_FIRST;
  hmap_entry_t *old = m->entries;
  if (!hmap_rebuild(m, old, m->capacity, cap))
    return false;
  free(old);
  return true;
}

/**
 * @brief Whether a key may be stored, growing when needed
 *
 * @param m map
 * @param key key
 * @return true when there is room
 */
static bool hmap_can_set(hmap_t *m, const char *key) {
  if (key[0] == '\0' || strlen(key) >= HMAP_KEY)
    return false;
  if (m->capacity == 0 || m->count * 100 >= m->capacity * HMAP_LOAD)
    return hmap_grow(m);
  return true;
}

void hmap_init(hmap_t *m) {
  m->entries = NULL;
  m->capacity = 0;
  m->count = 0;
}

void hmap_free(hmap_t *m) {
  free(m->entries);
  hmap_init(m);
}

void hmap_clear(hmap_t *m) {
  if (m->entries)
    memset(m->entries, 0, (size_t)m->capacity * sizeof(*m->entries));
  m->count = 0;
}

bool hmap_set(hmap_t *m, const char *key, int value) {
  if (!hmap_can_set(m, key))
    return false;
  int i = find_slot(m, key);
  entry_put(m, i, key, value);
  return true;
}

int hmap_get(const hmap_t *m, const char *key) {
  if (m->capacity == 0)
    return 0;
  int i = find_slot(m, key);
  if (strcmp(m->entries[i].key, key) != 0)
    return 0;
  return m->entries[i].value;
}

bool hmap_has(const hmap_t *m, const char *key) {
  if (m->capacity == 0 || key[0] == '\0')
    return false;
  int i = find_slot(m, key);
  return strcmp(m->entries[i].key, key) == 0;
}
