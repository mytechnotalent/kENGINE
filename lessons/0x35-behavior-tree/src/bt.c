/**
 * @file bt.c
 * @brief The behavior tree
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

bt_node_t bt_leaf(bt_fn fn) {
  bt_node_t n = {0};
  n.kind = BT_LEAF, n.fn = fn;
  return n;
}

bt_node_t bt_composite(bt_kind_t kind, bt_node_t *a, bt_node_t *b) {
  bt_node_t n = {0};
  n.kind = kind, n.kids[0] = a, n.kids[1] = b, n.count = 2;
  return n;
}

bt_node_t bt_inverter(bt_node_t *child) {
  bt_node_t n = {0};
  n.kind = BT_INVERTER, n.kids[0] = child, n.count = 1;
  return n;
}

/**
 * @brief Flip a status, leaving RUNNING alone
 *
 * @param st status
 * @return flipped status
 */
static bt_status_t invert(bt_status_t st) {
  if (st == BT_SUCCESS)
    return BT_FAILURE;
  return st == BT_FAILURE ? BT_SUCCESS : BT_RUNNING;
}

/**
 * @brief Run one sequence child
 *
 * @param n sequence
 * @param bb blackboard
 * @return child status
 */
static bt_status_t step_sequence(bt_node_t *n, void *bb) {
  bt_status_t st = bt_tick(n->kids[n->current], bb);
  n->current += st == BT_SUCCESS;
  return st;
}

/**
 * @brief Tick a sequence, resuming the running child
 *
 * @param n sequence
 * @param bb blackboard
 * @return status
 */
static bt_status_t tick_sequence(bt_node_t *n, void *bb) {
  bt_status_t st = BT_SUCCESS;
  while (st == BT_SUCCESS && n->current < n->count)
    st = step_sequence(n, bb);
  if (st != BT_RUNNING)
    n->current = 0;
  return st;
}

/**
 * @brief Run one selector child
 *
 * @param n selector
 * @param bb blackboard
 * @return child status
 */
static bt_status_t step_selector(bt_node_t *n, void *bb) {
  bt_status_t st = bt_tick(n->kids[n->current], bb);
  n->current += st == BT_FAILURE;
  return st;
}

/**
 * @brief Tick a selector, resuming the running child
 *
 * @param n selector
 * @param bb blackboard
 * @return status
 */
static bt_status_t tick_selector(bt_node_t *n, void *bb) {
  bt_status_t st = BT_FAILURE;
  while (st == BT_FAILURE && n->current < n->count)
    st = step_selector(n, bb);
  if (st != BT_RUNNING)
    n->current = 0;
  return st;
}

bt_status_t bt_tick(bt_node_t *n, void *bb) {
  if (n->kind == BT_LEAF)
    return n->fn(n, bb);
  if (n->kind == BT_INVERTER)
    return invert(bt_tick(n->kids[0], bb));
  return n->kind == BT_SEQUENCE ? tick_sequence(n, bb) : tick_selector(n, bb);
}
