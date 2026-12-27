/**
 * @file locks.h
 * @brief Header for keys and locked doors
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

#ifndef LOCKS_H
#define LOCKS_H

#include <stdbool.h>

/**
 * @brief Colors of key
 */
typedef enum {
  KEY_NONE,   // No key needed.
  KEY_RED,    // Red key.
  KEY_BLUE,   // Blue key.
  KEY_YELLOW, // Yellow key.
  KEY_KINDS,  // Number of key kinds.
} key_kind_t;

/**
 * @brief The keys carried, one bit per kind
 */
typedef struct {
  unsigned keys; // Bit set per carried key.
} keys_t;

/**
 * @brief A lock on a door
 */
typedef struct {
  key_kind_t need; // Key required, KEY_NONE for unlocked.
  bool open;       // Already open.
} door_t;

/**
 * @brief Carry nothing
 *
 * @param k keys
 * @return none
 */
void keys_init(keys_t *k);

/**
 * @brief Pick up a key
 *
 * @param k keys
 * @param key kind, KEY_NONE and out-of-range are refused
 * @return true when it was new
 */
bool keys_add(keys_t *k, key_kind_t key);

/**
 * @brief Whether a key is carried
 *
 * @param k keys
 * @param key kind
 * @return true when carried
 */
bool keys_has(const keys_t *k, key_kind_t key);

/**
 * @brief Try to open a door
 *
 * An unlocked door always opens; a locked one opens when its key is
 * carried. An open door reports false - there is nothing to open.
 *
 * @param d door
 * @param k keys
 * @return true when it opened now
 */
bool door_try(door_t *d, const keys_t *k);

#endif // LOCKS_H
