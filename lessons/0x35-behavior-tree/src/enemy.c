/**
 * @file enemy.c
 * @brief A guard whose decisions are a behavior tree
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

#include "enemy.h"
#include "raymath.h"
#include <math.h>

// Speeds in pixels per second.
#define CHASE_SPEED 160.0f
#define WANDER_SPEED 90.0f
// Radius of the wander circle in pixels.
#define WANDER_R 60.0f

// Leaves.
static bt_node_t n_range, n_attack, n_see, n_chase, n_wander;
// Composites.
static bt_node_t seq_attack, seq_chase, sel_chase, root;

/**
 * @brief Whether the player is in attack range
 *
 * @param n node, unused
 * @param bb context
 * @return success in range, failure otherwise
 */
static bt_status_t in_range(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  return Vector2Distance(c->player, c->enemy) < c->range ? BT_SUCCESS
                                                         : BT_FAILURE;
}

/**
 * @brief Whether the player is within sight
 *
 * @param n node, unused
 * @param bb context
 * @return success in sight, failure otherwise
 */
static bt_status_t see(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  return Vector2Distance(c->player, c->enemy) < c->sight ? BT_SUCCESS
                                                         : BT_FAILURE;
}

/**
 * @brief Attack for one tick
 *
 * @param n node, unused
 * @param bb context
 * @return always success
 */
static bt_status_t attack(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  c->action = "attack", c->flash += c->dt;
  return BT_SUCCESS;
}

/**
 * @brief Take one chase step
 *
 * @param n node, unused
 * @param bb context
 * @return always success
 */
static bt_status_t chase(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  c->action = "chase", c->flash = 0.0f;
  c->enemy = Vector2MoveTowards(c->enemy, c->player, CHASE_SPEED * c->dt);
  return BT_SUCCESS;
}

/**
 * @brief The point on the wander circle for the current phase
 *
 * @param c context
 * @return point in pixels
 */
static Vector2 wander_goal(const ai_ctx_t *c) {
  return (Vector2){c->home.x + cosf(c->phase) * WANDER_R,
                   c->home.y + sinf(c->phase) * WANDER_R};
}

/**
 * @brief Walk toward a point that circles around home
 *
 * @param n node, unused
 * @param bb context
 * @return always success
 */
static bt_status_t wander(bt_node_t *n, void *bb) {
  ai_ctx_t *c = bb;
  (void)n;
  c->action = "wander", c->flash = 0.0f, c->phase += c->dt;
  c->enemy = Vector2MoveTowards(c->enemy, wander_goal(c), WANDER_SPEED * c->dt);
  return BT_SUCCESS;
}

/**
 * @brief Build the leaf nodes
 *
 * @param none
 * @return none
 */
static void make_leaves(void) {
  n_range = bt_leaf(in_range);
  n_attack = bt_leaf(attack);
  n_see = bt_leaf(see);
  n_chase = bt_leaf(chase);
  n_wander = bt_leaf(wander);
}

bt_node_t *enemy_tree(void) {
  make_leaves();
  seq_attack = bt_composite(BT_SEQUENCE, &n_range, &n_attack);
  seq_chase = bt_composite(BT_SEQUENCE, &n_see, &n_chase);
  sel_chase = bt_composite(BT_SELECTOR, &seq_chase, &n_wander);
  root = bt_composite(BT_SELECTOR, &seq_attack, &sel_chase);
  return &root;
}
