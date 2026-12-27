/**
 * @file arena.h
 * @brief Header for the bump allocator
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

#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>

// Alignment of every allocation in bytes.
#define ARENA_ALIGN 8

/**
 * @brief A bump allocator over one block of memory
 */
typedef struct {
  unsigned char *data; // Backing memory.
  size_t size;         // Capacity in bytes.
  size_t used;         // Bytes handed out.
} arena_t;

/**
 * @brief Start an arena over existing memory
 *
 * A block that does not start on an aligned address loses its first bytes.
 *
 * @param a arena
 * @param data backing memory
 * @param size capacity in bytes
 * @return none
 */
void arena_init(arena_t *a, void *data, size_t size);

/**
 * @brief Hand out an aligned block
 *
 * @param a arena
 * @param size bytes wanted
 * @return pointer, or NULL when the request does not fit
 */
void *arena_alloc(arena_t *a, size_t size);

/**
 * @brief Reclaim everything at once
 *
 * @param a arena
 * @return none
 */
void arena_reset(arena_t *a);

/**
 * @brief Bytes handed out
 *
 * @param a arena
 * @return used bytes
 */
size_t arena_used(const arena_t *a);

/**
 * @brief Bytes still available
 *
 * @param a arena
 * @return free bytes
 */
size_t arena_left(const arena_t *a);

#endif // ARENA_H
