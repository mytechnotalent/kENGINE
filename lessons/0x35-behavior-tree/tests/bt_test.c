/**
 * @file bt_test.c
 * @brief Tests for the behavior tree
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

#include "bt.h"
#include <assert.h>
#include <stddef.h>

// Scripted results, one per leaf call.
static bt_status_t script[16];
// Calls made so far.
static int calls;

/**
 * @brief Return the next scripted status
 *
 * @param n node, unused
 * @param bb blackboard, unused
 * @return next status
 */
static bt_status_t scripted(bt_node_t *n, void *bb) {
  (void)n;
  (void)bb;
  return script[calls++];
}

/**
 * @brief A sequence succeeds when both children do
 *
 * @param none
 * @return none
 */
static void test_sequence(void) {
  bt_node_t a = bt_leaf(scripted), b = bt_leaf(scripted);
  bt_node_t seq = bt_composite(BT_SEQUENCE, &a, &b);
  script[0] = BT_SUCCESS, script[1] = BT_SUCCESS;
  calls = 0;
  assert(bt_tick(&seq, NULL) == BT_SUCCESS);
}

/**
 * @brief A sequence stops on failure and resets
 *
 * @param none
 * @return none
 */
static void test_sequence_fail(void) {
  bt_node_t a = bt_leaf(scripted), b = bt_leaf(scripted);
  bt_node_t seq = bt_composite(BT_SEQUENCE, &a, &b);
  script[0] = BT_SUCCESS, script[1] = BT_FAILURE;
  calls = 0;
  assert(bt_tick(&seq, NULL) == BT_FAILURE);
  assert(seq.current == 0);
}

/**
 * @brief A selector stops at the first success
 *
 * @param none
 * @return none
 */
static void test_selector(void) {
  bt_node_t a = bt_leaf(scripted), b = bt_leaf(scripted);
  bt_node_t sel = bt_composite(BT_SELECTOR, &a, &b);
  script[0] = BT_FAILURE, script[1] = BT_SUCCESS;
  calls = 0;
  assert(bt_tick(&sel, NULL) == BT_SUCCESS && calls == 2);
}

/**
 * @brief A running child is resumed, not restarted
 *
 * @param none
 * @return none
 */
static void test_running(void) {
  bt_node_t a = bt_leaf(scripted), b = bt_leaf(scripted);
  bt_node_t seq = bt_composite(BT_SEQUENCE, &a, &b);
  script[0] = BT_SUCCESS, script[1] = BT_RUNNING, script[2] = BT_SUCCESS;
  calls = 0;
  assert(bt_tick(&seq, NULL) == BT_RUNNING && calls == 2);
  assert(bt_tick(&seq, NULL) == BT_SUCCESS && calls == 3);
}

/**
 * @brief An inverter over a scripted leaf
 *
 * @param inv receives the inverter
 * @param a leaf, must outlive inv
 * @return none
 */
static void invert_setup(bt_node_t *inv, bt_node_t *a) {
  *a = bt_leaf(scripted);
  *inv = bt_inverter(a);
  script[0] = BT_SUCCESS, script[1] = BT_FAILURE, script[2] = BT_RUNNING;
  calls = 0;
}

/**
 * @brief The inverter flips finished results only
 *
 * @param none
 * @return none
 */
static void test_inverter(void) {
  bt_node_t a, inv;
  invert_setup(&inv, &a);
  assert(bt_tick(&inv, NULL) == BT_FAILURE);
  assert(bt_tick(&inv, NULL) == BT_SUCCESS);
  assert(bt_tick(&inv, NULL) == BT_RUNNING);
}

/**
 * @brief A sequence never runs the second child when the first fails
 *
 * @param none
 * @return none
 */
static void test_sequence_stops(void) {
  bt_node_t a = bt_leaf(scripted), b = bt_leaf(scripted);
  bt_node_t seq = bt_composite(BT_SEQUENCE, &a, &b);
  script[0] = BT_FAILURE, script[1] = BT_SUCCESS;
  calls = 0;
  assert(bt_tick(&seq, NULL) == BT_FAILURE && calls == 1);
}

/**
 * @brief A selector never runs the second child when the first succeeds
 *
 * @param none
 * @return none
 */
static void test_selector_stops(void) {
  bt_node_t a = bt_leaf(scripted), b = bt_leaf(scripted);
  bt_node_t sel = bt_composite(BT_SELECTOR, &a, &b);
  script[0] = BT_SUCCESS, script[1] = BT_FAILURE;
  calls = 0;
  assert(bt_tick(&sel, NULL) == BT_SUCCESS && calls == 1);
}

int main(void) {
  test_sequence(), test_sequence_fail();
  test_sequence_stops(), test_selector_stops();
  test_selector(), test_running(), test_inverter();
  return 0;
}
