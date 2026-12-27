/**
 * @file memuse_test.c
 * @brief Tests of the memory numbers
 * @author Kevin Thomas
 * @date December 26, 2026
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

#include "campaign.h"
#include "memuse.h"
#include "sim.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// One megabyte.
#define MB ((size_t)1024 * 1024)
// Rounds through the campaign.
#define ROUNDS 100

// Level in play.
static sim_t sim;

/**
 * @brief The unit is 1024 * 1024 bytes
 *
 * @param none
 * @return none
 */
static void test_unit(void) {
  assert(memuse_mb(0) == 0.0f && memuse_mb(MB) == 1.0f);
  assert(fabsf(memuse_mb(MB * 5 / 2) - 2.5f) < 0.001f);
}

/**
 * @brief Load the whole campaign many times
 *
 * @param rounds how many times
 * @return none
 */
static void load_all(int rounds) {
  for (int i = 0; i < rounds * CAMPAIGN_COUNT; ++i)
    assert(sim_load(&sim, CAMPAIGN[i % CAMPAIGN_COUNT].file, 1));
}

/**
 * @brief Loading levels again and again does not eat memory
 *
 * @param none
 * @return none
 */
static void test_no_leak(void) {
  load_all(1);
  size_t before = memuse_peak();
  load_all(ROUNDS);
  float grown = memuse_mb(memuse_peak() - before);
  printf("memory: %.1f MB more after %d rounds\n", grown, ROUNDS);
  assert(before > 0 && grown < 32.0f);
}

/**
 * @brief Write into every part of a block, so that it counts as used
 *
 * @param block block, volatile so that the compiler does not skip the work
 * @param size bytes
 * @return none
 */
static void touch(volatile char *block, size_t size) {
  for (size_t i = 0; i < size; i += 1024)
    block[i] = 1;
}

/**
 * @brief Memory counts once it is used, and the peak never goes down
 *
 * @param none
 * @return none
 */
static void test_peak(void) {
  size_t before = memuse_peak(), size = 64 * MB;
  char *block = malloc(size);
  assert(block != NULL), touch(block, size);
  size_t high = memuse_peak();
  free(block), assert(high >= before + 48 * MB && memuse_peak() >= high);
}

/**
 * @brief A level in play stays as small as its comment promises
 *
 * @param none
 * @return none
 */
static void test_state(void) {
  printf("memory: a level in play takes %zu bytes\n", sizeof(sim_t));
  assert(sizeof(sim_t) < 128 * 1024);
  assert(sizeof(sim_t) > sizeof(level_t) + sizeof(field_t));
}

int main(void) {
  test_unit(), test_no_leak(), test_peak(), test_state();
  puts("memory: every test passed");
  return 0;
}
