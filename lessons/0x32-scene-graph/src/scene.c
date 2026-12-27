/**
 * @file scene.c
 * @brief The node hierarchy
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

#include "scene.h"

void scene_init(scene_t *s) { s->count = 0; }

/**
 * @brief Whether an index names a live node
 *
 * @param s scene
 * @param i index
 * @return true when valid
 */
static bool node_ok(const scene_t *s, int i) {
  return i >= 0 && i < s->count && s->nodes[i].alive;
}

/**
 * @brief Initialize one slot
 *
 * @param n node
 * @param pos local position
 * @return none
 */
static void node_new(node_t *n, Vector2 pos) {
  *n = (node_t){pos, 0.0f, 1.0f, -1, -1, -1, true};
}

/**
 * @brief Whether a node is an ancestor of another
 *
 * @param s scene
 * @param maybe possible ancestor
 * @param of descendant
 * @return true when maybe is above of
 */
static bool is_ancestor(const scene_t *s, int maybe, int of) {
  for (int p = s->nodes[of].parent; p >= 0; p = s->nodes[p].parent)
    if (p == maybe)
      return true;
  return false;
}

/**
 * @brief Remove a child from one parent's list
 *
 * @param s scene
 * @param parent parent
 * @param child child
 * @return none
 */
static void unlink_child(scene_t *s, int parent, int child) {
  int *link = &s->nodes[parent].first_child;
  while (*link >= 0 && *link != child)
    link = &s->nodes[*link].next_sibling;
  if (*link == child)
    *link = s->nodes[child].next_sibling;
}

/**
 * @brief Unlink a node from its parent
 *
 * @param s scene
 * @param child node
 * @return none
 */
static void detach_node(scene_t *s, int child) {
  int p = s->nodes[child].parent;
  if (p >= 0)
    unlink_child(s, p, child);
  s->nodes[child].parent = -1;
  s->nodes[child].next_sibling = -1;
}

/**
 * @brief Whether an attach is legal
 *
 * @param s scene
 * @param child node to move
 * @param parent new parent
 * @return true when both exist, differ and form no cycle
 */
static bool can_attach(const scene_t *s, int child, int parent) {
  if (!node_ok(s, child) || !node_ok(s, parent) || child == parent)
    return false;
  return !is_ancestor(s, child, parent);
}

int scene_add(scene_t *s, int parent, Vector2 pos) {
  if (s->count >= SCENE_MAX)
    return -1;
  int i = s->count++;
  node_new(&s->nodes[i], pos);
  return parent >= 0 && !scene_attach(s, i, parent) ? -1 : i;
}

/**
 * @brief Put a node at the front of a parent's child list
 *
 * @param s scene
 * @param parent parent
 * @param child child
 * @return none
 */
static void link_front(scene_t *s, int parent, int child) {
  s->nodes[child].parent = parent;
  s->nodes[child].next_sibling = s->nodes[parent].first_child;
  s->nodes[parent].first_child = child;
}

bool scene_attach(scene_t *s, int child, int parent) {
  if (!can_attach(s, child, parent))
    return false;
  detach_node(s, child);
  link_front(s, parent, child);
  return true;
}

bool scene_detach(scene_t *s, int child) {
  if (!node_ok(s, child) || s->nodes[child].parent < 0)
    return false;
  detach_node(s, child);
  return true;
}

mat3_t scene_local(const scene_t *s, int i) {
  const node_t *n = &s->nodes[i];
  mat3_t m = mat3_translate(n->pos.x, n->pos.y);
  return mat3_mul(mat3_mul(m, mat3_rotate(n->rot)),
                  mat3_scale(n->scale, n->scale));
}

mat3_t scene_world(const scene_t *s, int i) {
  mat3_t local = scene_local(s, i);
  int parent = s->nodes[i].parent;
  if (parent < 0)
    return local;
  return mat3_mul(scene_world(s, parent), local);
}

int scene_children(const scene_t *s, int i) {
  if (!node_ok(s, i))
    return 0;
  int n = 0;
  for (int c = s->nodes[i].first_child; c >= 0; c = s->nodes[c].next_sibling)
    ++n;
  return n;
}
