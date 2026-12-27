/**
 * @file arena_test.c
 * @brief Tests for the bump allocator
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

#include "arena.h"
#include <assert.h>
#include <stdint.h>

/**
 * @brief Bytes that start on an aligned address
 */
typedef struct {
  _Alignas(ARENA_ALIGN) unsigned char bytes[256]; // Raw memory.
} block_t;

// Backing memory for the tests.
static block_t block;

/**
 * @brief A fresh arena is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  arena_t a;
  arena_init(&a, block.bytes, sizeof(block.bytes));
  assert(arena_used(&a) == 0);
  assert(arena_left(&a) == sizeof(block.bytes));
}

/**
 * @brief Allocations are aligned and counted
 *
 * @param none
 * @return none
 */
static void test_alloc(void) {
  arena_t a;
  arena_init(&a, block.bytes, sizeof(block.bytes));
  void *p = arena_alloc(&a, 1);
  assert(p == block.bytes);
  assert(arena_used(&a) == ARENA_ALIGN);
  assert((uintptr_t)p % ARENA_ALIGN == 0);
}

/**
 * @brief Two allocations do not overlap
 *
 * @param none
 * @return none
 */
static void test_distinct(void) {
  arena_t a;
  arena_init(&a, block.bytes, sizeof(block.bytes));
  unsigned char *p = arena_alloc(&a, 8);
  unsigned char *q = arena_alloc(&a, 8);
  assert(q == p + ARENA_ALIGN);
}

/**
 * @brief Exhaustion returns NULL and consumes nothing
 *
 * @param none
 * @return none
 */
static void test_exhaust(void) {
  arena_t a;
  arena_init(&a, block.bytes, sizeof(block.bytes));
  assert(arena_alloc(&a, sizeof(block.bytes)) != NULL);
  assert(arena_alloc(&a, 1) == NULL);
  assert(arena_used(&a) == sizeof(block.bytes));
}

/**
 * @brief Reset reclaims everything
 *
 * @param none
 * @return none
 */
static void test_reset(void) {
  arena_t a;
  arena_init(&a, block.bytes, sizeof(block.bytes));
  arena_alloc(&a, 64);
  arena_reset(&a);
  assert(arena_used(&a) == 0);
  assert(arena_alloc(&a, 64) == block.bytes);
}

/**
 * @brief A misaligned block still hands out aligned addresses
 *
 * @param none
 * @return none
 */
static void test_misaligned(void) {
  arena_t a;
  arena_init(&a, block.bytes + 1, sizeof(block.bytes) - 1);
  void *p = arena_alloc(&a, 8);
  assert(p == block.bytes + ARENA_ALIGN);
  assert(arena_used(&a) + arena_left(&a) == sizeof(block.bytes) - ARENA_ALIGN);
}

/**
 * @brief Sizes that wrap when rounded up are refused
 *
 * @param none
 * @return none
 */
static void test_huge(void) {
  arena_t a;
  arena_init(&a, block.bytes, sizeof(block.bytes));
  assert(arena_alloc(&a, SIZE_MAX) == NULL);
  assert(arena_alloc(&a, SIZE_MAX - ARENA_ALIGN) == NULL);
  assert(arena_used(&a) == 0);
}

int main(void) {
  test_init(), test_alloc(), test_distinct();
  test_exhaust(), test_reset();
  test_misaligned(), test_huge();
  return 0;
}
