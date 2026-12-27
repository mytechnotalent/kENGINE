/**
 * @file loader_test.c
 * @brief Tests for sound loading state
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

#include "loader.h"
#include "soundfx.h"
#include "bank.h"
#include <assert.h>

// Sound data shared by the tests that decode files.
static sfx_bank_t bank;

/**
 * @brief Build a small manifest
 *
 * @param m manifest
 * @return none
 */
static void make_manifest(sfx_manifest_t *m) {
  sfx_init(m);
  sfx_add(m, "shot", "assets/sfx/shot.ogg");
  sfx_add(m, "hit", "assets/sfx/hit.ogg");
}

/**
 * @brief Build manifest and loader
 *
 * @param m manifest
 * @param l loader
 * @return none
 */
static void setup(sfx_manifest_t *m, sfx_loader_t *l) {
  make_manifest(m);
  loader_init(l, m);
}

/**
 * @brief Init marks all unloaded
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  setup(&m, &l);
  assert(loader_status(&l, 0) == SFX_UNLOADED);
  assert(loader_status(&l, 1) == SFX_UNLOADED);
}

/**
 * @brief Loaded and failed are tracked
 *
 * @param none
 * @return none
 */
static void test_marks(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  setup(&m, &l);
  loader_mark_loaded(&l, 0);
  loader_mark_failed(&l, 1);
  assert(loader_loaded_count(&l) == 1 && loader_failed_count(&l) == 1);
}

/**
 * @brief Not ready until all loaded
 *
 * @param none
 * @return none
 */
static void test_not_ready(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  setup(&m, &l);
  loader_mark_loaded(&l, 0);
  assert(!loader_ready(&l));
}

/**
 * @brief Ready when all loaded
 *
 * @param none
 * @return none
 */
static void test_ready(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  setup(&m, &l);
  loader_mark_loaded(&l, 0);
  loader_mark_loaded(&l, 1);
  assert(loader_ready(&l));
}

/**
 * @brief Bad index is safe
 *
 * @param none
 * @return none
 */
static void test_bad_index(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  setup(&m, &l);
  loader_mark_loaded(&l, 99);
  assert(loader_status(&l, 99) == SFX_FAILED);
  assert(loader_loaded_count(&l) == 0);
}

/**
 * @brief Decoding reads the real files
 *
 * @param none
 * @return none
 */
static void test_decode(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  make_manifest(&m);
  bank_decode(&bank, &m, &l);
  assert(loader_ready(&l) && bank.waves[0].frameCount == 3969);
  bank_unload(&bank);
}

/**
 * @brief A missing file is marked failed and the others still load
 *
 * @param none
 * @return none
 */
static void test_ghost(void) {
  sfx_manifest_t m;
  sfx_loader_t l;
  make_manifest(&m), sfx_add(&m, "ghost", "assets/sfx/ghost.ogg");
  bank_decode(&bank, &m, &l), bank_unload(&bank);
  assert(loader_status(&l, 2) == SFX_FAILED);
  assert(loader_loaded_count(&l) == 2);
}

int main(void) {
  test_init(), test_marks();
  test_not_ready(), test_ready();
  test_bad_index(), test_decode();
  test_ghost();
  return 0;
}
