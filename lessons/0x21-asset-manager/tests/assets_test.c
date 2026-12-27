/**
 * @file assets_test.c
 * @brief Tests for the reference-counted asset cache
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

#include "assets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

// Count of successful loads and of releases.
static int loads;
static int frees;
// Unique names for the capacity test, one more than fits.
static const char *NAMES[] = {"n0",  "n1",  "n2",  "n3",  "n4",  "n5",
                              "n6",  "n7",  "n8",  "n9",  "n10", "n11",
                              "n12", "n13", "n14", "n15", "n16"};

/**
 * @brief Fake loader that fails for the name "bad"
 *
 * @param name asset name
 * @return allocated int, or NULL
 */
static void *fake_load(const char *name) {
  if (strcmp(name, "bad") == 0)
    return NULL;
  int *p = malloc(sizeof(*p));
  if (p)
    *p = 42, ++loads;
  return p;
}

/**
 * @brief Fake releaser
 *
 * @param data loaded int
 * @return none
 */
static void fake_free(void *data) {
  ++frees;
  free(data);
}

/**
 * @brief Reset the counters
 *
 * @param none
 * @return none
 */
static void reset_counts(void) {
  loads = 0;
  frees = 0;
}

/**
 * @brief A new cache is empty
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  assets_t a;
  assets_init(&a, fake_load, fake_free);
  assert(assets_count(&a) == 0);
  assert(assets_refs(&a, "x") == 0);
}

/**
 * @brief Two acquires load once and count two references
 *
 * @param none
 * @return none
 */
static void test_load_once(void) {
  assets_t a;
  reset_counts(), assets_init(&a, fake_load, fake_free);
  assert(assets_acquire(&a, "sprite") != NULL);
  assert(assets_acquire(&a, "sprite") != NULL);
  assert(loads == 1 && assets_refs(&a, "sprite") == 2);
}

/**
 * @brief The last release unloads
 *
 * @param none
 * @return none
 */
static void test_release(void) {
  assets_t a;
  reset_counts(), assets_init(&a, fake_load, fake_free);
  assets_acquire(&a, "sprite"), assets_acquire(&a, "sprite");
  assert(assets_release(&a, "sprite") && frees == 0);
  assert(assets_release(&a, "sprite") && frees == 1);
  assert(assets_count(&a) == 0);
}

/**
 * @brief Releasing one asset leaves the others intact
 *
 * @param none
 * @return none
 */
static void test_two(void) {
  assets_t a;
  reset_counts(), assets_init(&a, fake_load, fake_free);
  assets_acquire(&a, "a"), assets_acquire(&a, "b");
  assert(assets_release(&a, "a"));
  assert(assets_count(&a) == 1 && assets_refs(&a, "b") == 1);
}

/**
 * @brief A failed load caches nothing
 *
 * @param none
 * @return none
 */
static void test_fail(void) {
  assets_t a;
  reset_counts(), assets_init(&a, fake_load, fake_free);
  assert(assets_acquire(&a, "bad") == NULL);
  assert(assets_count(&a) == 0 && loads == 0);
}

/**
 * @brief The cache stops at its capacity
 *
 * @param none
 * @return none
 */
static void test_capacity(void) {
  assets_t a;
  assets_init(&a, fake_load, fake_free);
  for (int i = 0; i < ASSETS_MAX; ++i)
    assert(assets_acquire(&a, NAMES[i]) != NULL);
  assert(assets_acquire(&a, NAMES[ASSETS_MAX]) == NULL);
}

int main(void) {
  test_init(), test_load_once(), test_release();
  test_two(), test_fail(), test_capacity();
  return 0;
}
