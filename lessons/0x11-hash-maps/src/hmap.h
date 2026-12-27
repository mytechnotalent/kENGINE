/**
 * @file hmap.h
 * @brief Header for the string-to-int hash map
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

#ifndef HMAP_H
#define HMAP_H

#include <stdbool.h>

// Maximum key length including the terminator.
#define HMAP_KEY 32
// Capacity of a new map once it first grows.
#define HMAP_FIRST 16
// Grow when count reaches this percentage of capacity.
#define HMAP_LOAD 70

/**
 * @brief One key and its value
 */
typedef struct {
  char key[HMAP_KEY]; // Key, empty for a free slot.
  int value;          // Stored value.
} hmap_entry_t;

/**
 * @brief A string-to-int hash map with linear probing
 */
typedef struct {
  hmap_entry_t *entries; // Slots.
  int capacity;          // Number of slots.
  int count;             // Used slots.
} hmap_t;

/**
 * @brief Start an empty map
 *
 * @param m map
 * @return none
 */
void hmap_init(hmap_t *m);

/**
 * @brief Release the slots
 *
 * @param m map
 * @return none
 */
void hmap_free(hmap_t *m);

/**
 * @brief Drop every key but keep the slots
 *
 * @param m map
 * @return none
 */
void hmap_clear(hmap_t *m);

/**
 * @brief Store a value, replacing an existing key
 *
 * @param m map
 * @param key key, not empty and shorter than HMAP_KEY
 * @param value value
 * @return false for an empty key, a long key or out of memory
 */
bool hmap_set(hmap_t *m, const char *key, int value);

/**
 * @brief Look up a key
 *
 * @param m map
 * @param key key
 * @return stored value, or 0 when missing
 */
int hmap_get(const hmap_t *m, const char *key);

/**
 * @brief Whether a key exists
 *
 * @param m map
 * @param key key
 * @return true when present
 */
bool hmap_has(const hmap_t *m, const char *key);

#endif // HMAP_H
