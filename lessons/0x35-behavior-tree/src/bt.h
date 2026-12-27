/**
 * @file bt.h
 * @brief Header for the behavior tree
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

#ifndef BT_H
#define BT_H

#include <stdbool.h>

// Children per composite in this small tree.
#define BT_CHILDREN 2

/**
 * @brief Result of one tick
 */
typedef enum {
  BT_SUCCESS, // Done, good.
  BT_FAILURE, // Done, bad.
  BT_RUNNING, // Not finished, tick again later.
} bt_status_t;

/**
 * @brief Kinds of node
 */
typedef enum {
  BT_LEAF,     // Calls a function.
  BT_SEQUENCE, // Succeeds when every child succeeds.
  BT_SELECTOR, // Succeeds when any child succeeds.
  BT_INVERTER, // Flips success and failure.
} bt_kind_t;

struct bt_node;

/**
 * @brief Leaf behavior
 */
typedef bt_status_t (*bt_fn)(struct bt_node *n, void *blackboard);

/**
 * @brief One node of the tree
 */
typedef struct bt_node {
  bt_kind_t kind;                    // Node kind.
  bt_fn fn;                          // Leaf behavior.
  struct bt_node *kids[BT_CHILDREN]; // Children.
  int count;                         // Children used.
  int current;                       // Child in progress.
} bt_node_t;

/**
 * @brief Make a leaf node
 *
 * @param fn behavior
 * @return node by value
 */
bt_node_t bt_leaf(bt_fn fn);

/**
 * @brief Make a composite with two children
 *
 * @param kind BT_SEQUENCE or BT_SELECTOR
 * @param a first child
 * @param b second child
 * @return node by value
 */
bt_node_t bt_composite(bt_kind_t kind, bt_node_t *a, bt_node_t *b);

/**
 * @brief Make an inverter around one child
 *
 * @param child child
 * @return node by value
 */
bt_node_t bt_inverter(bt_node_t *child);

/**
 * @brief Run one tick of the tree
 *
 * @param n root or subtree
 * @param blackboard shared context
 * @return status of this subtree
 */
bt_status_t bt_tick(bt_node_t *n, void *blackboard);

#endif // BT_H
