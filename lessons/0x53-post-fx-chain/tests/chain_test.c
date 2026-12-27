/**
 * @file chain_test.c
 * @brief Tests for the ping-pong effect chain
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

#include "chain.h"
#include <assert.h>
#include <stddef.h>

// Recorded pass data.
static int effects[CHAIN_MAX];
static int froms[CHAIN_MAX];
static int tos[CHAIN_MAX];
static int n;

/**
 * @brief Record one pass
 *
 * @param effect effect id
 * @param from source target
 * @param to destination target
 * @param user unused
 * @return none
 */
static void record(int effect, int from, int to, void *user) {
  (void)user;
  effects[n] = effect, froms[n] = from, tos[n] = to;
  ++n;
}

/**
 * @brief A new chain starts in target 0
 *
 * @param none
 * @return none
 */
static void test_init(void) {
  chain_t c;
  chain_init(&c);
  assert(c.count == 0 && c.src == 0 && c.dst == 1);
}

/**
 * @brief Steps are added up to capacity
 *
 * @param none
 * @return none
 */
static void test_add(void) {
  chain_t c;
  chain_init(&c);
  for (int i = 0; i < CHAIN_MAX; ++i)
    assert(chain_add(&c, (chain_step_t){i, true}));
  assert(!chain_add(&c, (chain_step_t){9, true}));
}

/**
 * @brief Toggling flips the flag and is bounds-checked
 *
 * @param none
 * @return none
 */
static void test_toggle(void) {
  chain_t c;
  chain_init(&c);
  chain_add(&c, (chain_step_t){0, false});
  assert(chain_toggle(&c, 0) && c.steps[0].on);
  assert(!chain_toggle(&c, 5));
}

/**
 * @brief A chain with two enabled passes around a disabled one
 *
 * @param c chain
 * @return none
 */
static void two_passes(chain_t *c) {
  chain_init(c);
  chain_add(c, (chain_step_t){10, true});
  chain_add(c, (chain_step_t){11, false});
  chain_add(c, (chain_step_t){12, true});
}

/**
 * @brief Disabled passes are skipped and the image ends in target 0
 *
 * @param none
 * @return none
 */
static void test_run(void) {
  chain_t c;
  two_passes(&c);
  n = 0;
  assert(chain_run(&c, record, NULL) == 2);
  assert(c.src == 0);
}

/**
 * @brief The enabled passes ping-pong between the targets
 *
 * @param none
 * @return none
 */
static void test_run_order(void) {
  chain_t c;
  two_passes(&c);
  n = 0;
  chain_run(&c, record, NULL);
  assert(effects[0] == 10 && froms[0] == 0 && tos[0] == 1);
  assert(effects[1] == 12 && froms[1] == 1 && tos[1] == 0);
}

/**
 * @brief One pass moves the image to target 1
 *
 * @param none
 * @return none
 */
static void test_odd(void) {
  chain_t c;
  chain_init(&c);
  chain_add(&c, (chain_step_t){3, true});
  n = 0;
  assert(chain_run(&c, record, NULL) == 1);
  assert(c.src == 1 && froms[0] == 0 && tos[0] == 1);
}

/**
 * @brief Nothing enabled runs nothing
 *
 * @param none
 * @return none
 */
static void test_empty_run(void) {
  chain_t c;
  chain_init(&c);
  chain_add(&c, (chain_step_t){0, false});
  n = 0;
  assert(chain_run(&c, record, NULL) == 0);
  assert(c.src == 0 && n == 0);
}

/**
 * @brief Every run starts from target 0, whatever the last run left behind
 *
 * @param none
 * @return none
 */
static void test_two_frames(void) {
  chain_t c;
  chain_init(&c);
  chain_add(&c, (chain_step_t){3, true});
  n = 0;
  chain_run(&c, record, NULL), chain_run(&c, record, NULL);
  assert(froms[1] == 0 && tos[1] == 1 && c.src == 1);
}

int main(void) {
  test_two_frames();
  test_init(), test_add(), test_toggle();
  test_run(), test_run_order(), test_odd(), test_empty_run();
  return 0;
}
